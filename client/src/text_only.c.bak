// Calc2PC - calculator side (TI-84 Plus CE, CE C/C++ toolchain)
//
// The calculator is the USB HOST; the Pico is the device (vendor class, bulk):
//   calc -> Pico : bulk OUT 0x01  (forwarded to the PC as BLE notifications)
//   Pico -> calc : bulk IN  0x81  (what the PC wrote over BLE)
//
// Screen (TI-OS home screen, 10 rows x 26 columns):
//   rows 0-7 : log of received text and sent messages
//   rows 8-9 : the message you are typing
//
// Keys:  [Alpha] toggle letters/numbers   [Del] backspace   [Enter] send   [Clear] quit
//        Letters use the blue alpha labels (A-Z), [0] is space in letter mode.
//        The cursor shows the mode:  _ = letters   # = numbers

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <tice.h>
#include <usbdrvce.h>

#define USB_VID 0xCAFE // matches usb_descriptors.c; PID is not checked

#define EP_OUT  (USB_HOST_TO_DEVICE | 1) // 0x01
#define EP_IN   (USB_DEVICE_TO_HOST | 1) // 0x81
#define EP_SIZE 64

#define COLS     26
#define OUT_ROWS 8                   // log: rows 0..7
#define IN_ROW   OUT_ROWS            // input: rows 8..9
#define IN_CAP   50                  // 26 + 25 columns, minus one for the cursor
                                     // (the last screen cell is left unused so the OS never scrolls)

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

// ---------------------------------------------------------------------------
// Screen: log area (rows 0-7)
// ---------------------------------------------------------------------------
#define LINE_CAP 64
static char line_buf[LINE_CAP];
static uint8_t line_len = 0;
static char log_lines[OUT_ROWS][COLS + 1];
static uint8_t log_col = 0;
static bool log_dirty = true;


static void log_init(void) {
    for (int r = 0; r < OUT_ROWS; r++) {
        memset(log_lines[r], ' ', COLS);
        log_lines[r][COLS] = '\0';
    }
    log_col = 0;
}

static void log_newline(void) {
    memmove(log_lines[0], log_lines[1], (OUT_ROWS - 1) * (COLS + 1));
    memset(log_lines[OUT_ROWS - 1], ' ', COLS);
    log_lines[OUT_ROWS - 1][COLS] = '\0';
    log_col = 0;
    log_dirty = true;
}

static void log_putc(char c) {
    if (c == '\n') {
        log_newline();
    } else if (c >= 0x20 && c < 0x7F) {
        if (log_col >= COLS)
            log_newline();
        log_lines[OUT_ROWS - 1][log_col++] = c;
        log_dirty = true;
    }
}

static void log_puts(const char *s) {
    while (*s)
        log_putc(*s++);
}

static void log_line(const char *s) { // a message on its own line
    if (log_col)
        log_newline();
    log_puts(s);
    log_newline();
}

static void draw_log(void) {
    for (int r = 0; r < OUT_ROWS; r++) {
        os_SetCursorPos(r, 0);
        os_PutStrFull(log_lines[r]);
    }
    log_dirty = false;
}

// ---------------------------------------------------------------------------
// Screen: message being typed (rows 8-9)
// ---------------------------------------------------------------------------

static char in_buf[IN_CAP + 1];
static uint8_t in_len = 0;
static bool alpha_mode = true;       // true = letters, false = numbers
static bool in_dirty = true;

static void draw_input(void) {
    char text[2 * COLS];
    memset(text, ' ', sizeof(text));
    memcpy(text, in_buf, in_len);
    text[in_len] = alpha_mode ? '_' : '#';

    char row_a[COLS + 1], row_b[COLS];
    memcpy(row_a, text, COLS);
    row_a[COLS] = '\0';
    memcpy(row_b, text + COLS, COLS - 1); // only 25 columns on the last row
    row_b[COLS - 1] = '\0';

    os_SetCursorPos(IN_ROW, 0);
    os_PutStrFull(row_a);
    os_SetCursorPos(IN_ROW + 1, 0);
    os_PutStrFull(row_b);
    in_dirty = false;
}

static const char letter_map[0x40] = {
    [sk_Math] = 'A',  [sk_Apps] = 'B',  [sk_Prgm] = 'C',  [sk_Recip] = 'D',
    [sk_Sin]  = 'E',  [sk_Cos]  = 'F',  [sk_Tan]  = 'G',  [sk_Power] = 'H',
    [sk_Square] = 'I', [sk_Comma] = 'J', [sk_LParen] = 'K', [sk_RParen] = 'L',
    [sk_Div]  = 'M',  [sk_Log]  = 'N',  [sk_7]    = 'O',  [sk_8]     = 'P',
    [sk_9]    = 'Q',  [sk_Mul]  = 'R',  [sk_Ln]   = 'S',  [sk_4]     = 'T',
    [sk_5]    = 'U',  [sk_6]    = 'V',  [sk_Sub]  = 'W',  [sk_Store] = 'X',
    [sk_1]    = 'Y',  [sk_2]    = 'Z',  [sk_0]    = ' ',  [sk_DecPnt] = ':',
    [sk_Add]  = '"',  [sk_Chs]  = '?',
};

static const char number_map[0x40] = {
    [sk_0] = '0', [sk_1] = '1', [sk_2] = '2', [sk_3] = '3', [sk_4] = '4',
    [sk_5] = '5', [sk_6] = '6', [sk_7] = '7', [sk_8] = '8', [sk_9] = '9',
    [sk_DecPnt] = '.', [sk_Add] = '+', [sk_Sub] = '-', [sk_Mul] = '*',
    [sk_Div] = '/', [sk_LParen] = '(', [sk_RParen] = ')', [sk_Comma] = ',',
    [sk_Power] = '^', [sk_Chs] = '-',
};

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
    if (total == 0 || total > sizeof(cfg)) {
        log_line("bad config length");
        return;
    }
    if (usb_GetConfigurationDescriptor(device, 0, (usb_configuration_descriptor_t *)cfg,
                                       total, &transferred) != USB_SUCCESS ||
        usb_SetConfiguration(device, (usb_configuration_descriptor_t *)cfg,
                             transferred) != USB_SUCCESS) {
        log_line("set config failed");
        return;
    }

    detach();
    dev = usb_RefDevice(device);
    device_ready = true;
    log_line("Device ready.");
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
                log_line("Device disconnected.");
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

// Keeps one IN transfer scheduled and prints whatever arrives into the log.
static void poll_incoming(void) {
    if (rx_done) {
        rx_done = false;
        if (rx_status == USB_TRANSFER_COMPLETED) {
            for (size_t i = 0; i < rx_len; i++) {
                char c = (char)rx_buf[i];
                if (c == '\n' || line_len >= LINE_CAP - 1) {
                    line_buf[line_len] = '\0';
                    if (line_len)
                        log_line(line_buf);
                    line_len = 0;
                } else {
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

static void send_message(void) {
    if (!in_len)
        return;
    if (!device_ready || !dev) {
        log_line("Not connected.");
        return;
    }

    memcpy(tx_buf, in_buf, in_len);
    tx_buf[in_len] = '\n';
    size_t len = in_len + 1;

    usb_endpoint_t ep_out = usb_GetDeviceEndpoint(dev, EP_OUT);
    size_t sent = 0;
    if (!ep_out || usb_Transfer(ep_out, tx_buf, len, 3, &sent) != USB_SUCCESS) {
        log_line("Send failed.");
        return;
    }

    if (log_col)
        log_newline();
    log_putc('>');
    log_putc(' ');
    for (uint8_t i = 0; i < in_len; i++)
        log_putc(in_buf[i]);
    log_newline();

    in_len = 0;
    in_dirty = true;
}

static void handle_key(sk_key_t key) {
    if (key == sk_Alpha) {
        alpha_mode = !alpha_mode;
        in_dirty = true;
    } else if (key == sk_Del) {
        if (in_len) {
            in_len--;
            in_dirty = true;
        }
    } else if (key == sk_Enter) {
        send_message();
    } else if (key < sizeof(letter_map)) {
        char c = alpha_mode ? letter_map[key] : number_map[key];
        if (c && in_len < IN_CAP) {
            in_buf[in_len++] = c;
            in_dirty = true;
        }
    }
}

int main(void) {
    os_ClrHome();
    os_DisableCursor();
    log_init();
    log_line("Calc2PC Client");
    log_line("Waiting for device...");

    if (usb_Init(handle_usb_event, NULL, NULL, USB_DEFAULT_INIT_FLAGS) != USB_SUCCESS) {
        os_ClrHome();
        os_PutStrFull("USB init failed.");
        usb_Cleanup(); // must be called even when usb_Init fails
        while (!os_GetCSC()) { }
        return 1;
    }

    while (true) {
        sk_key_t key = os_GetCSC();
        if (key == sk_Clear)
            break;
        if (key)
            handle_key(key);

        if (usb_HandleEvents() != USB_SUCCESS)
            break;
        poll_incoming();

        if (log_dirty)
            draw_log();
        if (in_dirty)
            draw_input();
    }

    detach();
    usb_Cleanup();
    os_ClrHome();
    return 0;
}