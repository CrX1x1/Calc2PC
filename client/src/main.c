// Calc2PC - calculator-side USB host and message buffering.
// USB code heavily based on AI generated code.

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <usbdrvce.h>
#include <tice.h>

#define USB_VID 0xCAFE // matches usb_descriptors.c; PID is not checked

#define EP_OUT  (USB_HOST_TO_DEVICE | 1) // 0x01
#define EP_IN   (USB_DEVICE_TO_HOST | 1) // 0x81
#define EP_SIZE 64

#define LINE_CAP 256      // must exceed the gateway's max_len (240) so a message is never split
#define MESSAGE_COUNT 16  // unread messages kept; the oldest is dropped when full

// ---------------------------------------------------------------------------
// USB state
// ---------------------------------------------------------------------------

static usb_device_t dev = NULL;      // the Pico once configured, otherwise NULL
static bool device_ready = false;
static bool read_pending = false;
static bool rx_done = false;
static usb_transfer_status_t rx_status;
static size_t rx_len;
static uint8_t rx_buf[EP_SIZE];      // USB buffers must live in RAM
static uint8_t tx_buf[EP_SIZE];
static char line_buf[LINE_CAP];
static size_t line_len;
static char messages[MESSAGE_COUNT][LINE_CAP];
static uint8_t message_head, message_tail, message_used;

static void buffer_message(void) {
    line_buf[line_len] = '\0';
    if (message_used == MESSAGE_COUNT) {
        message_head = (message_head + 1) % MESSAGE_COUNT;
        message_used--;
    }
    memcpy(messages[message_tail], line_buf, line_len + 1);
    message_tail = (message_tail + 1) % MESSAGE_COUNT;
    message_used++;
    line_len = 0;
}

// Retrieve the oldest complete received message; returns false when empty.
bool message_get(char *dest, size_t capacity) {
    if (!dest || !capacity || !message_used)
        return false;
    size_t len = strlen(messages[message_head]);
    if (len >= capacity)
        len = capacity - 1;
    memcpy(dest, messages[message_head], len);
    dest[len] = '\0';
    message_head = (message_head + 1) % MESSAGE_COUNT;
    message_used--;
    return true;
}

// ---------------------------------------------------------------------------
// USB host side
// ---------------------------------------------------------------------------

static void detach(void) {
    device_ready = false;
    read_pending = false;
    if (dev) {
        usb_UnrefDevice(dev);
        dev = NULL;
    }
}

// Runs once the device has been reset and enabled: check it is the Pico and select its configuration.
// (Endpoints other than the control pipe only exist after usb_SetConfiguration.)
static void attach(usb_device_t device) {
    usb_device_descriptor_t desc;
    static uint8_t cfg[128];
    size_t transferred = 0;

    if (usb_GetDeviceDescriptor(device, &desc, sizeof(desc), &transferred) != USB_SUCCESS ||
        transferred < sizeof(desc))
        return;
    if (desc.idVendor != USB_VID)
        return; // some other USB device

    size_t total = usb_GetConfigurationDescriptorTotalLength(device, 0);
    if (total == 0 || total > sizeof(cfg))
        return;
    if (usb_GetConfigurationDescriptor(device, 0, (usb_configuration_descriptor_t *)cfg,
                                       total, &transferred) != USB_SUCCESS ||
        usb_SetConfiguration(device, (usb_configuration_descriptor_t *)cfg,
                             transferred) != USB_SUCCESS)
        return;

    detach();
    dev = usb_RefDevice(device);
    device_ready = true;
}

static usb_error_t handle_usb_event(usb_event_t event, void *event_data,
                                    usb_callback_data_t *callback_data) {
    (void)callback_data;
    // If the calculator is acting as a USB device (plugged into a PC), leave it alone.
    if ((usb_GetRole() & USB_ROLE_DEVICE) == USB_ROLE_DEVICE)
        return USB_SUCCESS;

    switch (event) {
        case USB_DEVICE_CONNECTED_EVENT:
            usb_ResetDevice(event_data); // USB_DEVICE_ENABLED_EVENT follows the reset
            break;
        case USB_DEVICE_ENABLED_EVENT:
            attach(event_data);
            break;
        case USB_DEVICE_DISCONNECTED_EVENT:
        case USB_DEVICE_DISABLED_EVENT:
            if (event_data == dev) {
                detach();
            }
            break;
        default:
            break;
    }
    return USB_SUCCESS;
}

static usb_error_t rx_callback(usb_endpoint_t endpoint, usb_transfer_status_t status,
                               size_t transferred, usb_transfer_data_t *data) {
    (void)endpoint;
    (void)data;
    rx_status = status;
    rx_len = (status == USB_TRANSFER_COMPLETED) ? transferred : 0;
    read_pending = false;
    rx_done = true;
    return USB_SUCCESS;
}

// Keeps one IN transfer scheduled and buffers complete newline-delimited messages.
static void poll_incoming(void) {
    if (rx_done) {
        rx_done = false;
        if (rx_status == USB_TRANSFER_COMPLETED) {
            for (size_t i = 0; i < rx_len; i++) {
                char c = (char)rx_buf[i];
                if (c == '\n') {
                    if (line_len)       // ignore empty lines
                        buffer_message();
                } else if (c >= 0x20 && c < 0x7F) { // printable ASCII only; drops \r and other control chars
                    if (line_len >= LINE_CAP - 1)
                        buffer_message(); // overlong line: flush it, then keep this character
                    line_buf[line_len++] = c;
                }
            }
        } else if (rx_status & (USB_TRANSFER_NO_DEVICE | USB_TRANSFER_CANCELLED)) {
            device_ready = false; // the disconnect event does the cleanup
        }
    }
    if (device_ready && dev && !read_pending) {
        usb_endpoint_t ep_in = usb_GetDeviceEndpoint(dev, EP_IN);
        if (ep_in && usb_ScheduleTransfer(ep_in, rx_buf, sizeof(rx_buf), rx_callback, NULL) == USB_SUCCESS)
            read_pending = true;
    }
}

// Send one message as a newline-terminated USB bulk transfer.
usb_error_t send_message(const char *message, size_t message_len) {
    if (!message || message_len >= sizeof(tx_buf) || !device_ready || !dev)
        return USB_ERROR_INVALID_PARAM;
    memcpy(tx_buf, message, message_len);
    tx_buf[message_len] = '\n';
    usb_endpoint_t ep_out = usb_GetDeviceEndpoint(dev, EP_OUT);
    size_t sent = 0;
    if (!ep_out)
        return USB_ERROR_NO_DEVICE;
    return usb_Transfer(ep_out, tx_buf, message_len + 1, 3, &sent);
}

int main(void) {
    gfx_Begin();
    gfx_SetDrawBuffer();
    if (usb_Init(handle_usb_event, NULL, NULL, USB_DEFAULT_INIT_FLAGS) != USB_SUCCESS)
        return 1;
    while (true) {
        if (usb_HandleEvents() != USB_SUCCESS)
            break;
        poll_incoming();
    }
    detach();
    usb_Cleanup();
    gfx_End();
    return 0;
}