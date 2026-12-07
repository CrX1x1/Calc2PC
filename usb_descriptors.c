// usb descriptors, drafted by AI.
#include <string.h>
#include "tusb.h"
#include "pico/unique_id.h"

// ---------------------------------------------------------------------------
// IDs. 0xCafe is TinyUSB's placeholder VID: fine for a hobby device on your own PC,
// not OK to ship. Change both to your own (or a PID you're licensed to use).
// ---------------------------------------------------------------------------
#define USB_VID 0xCafe
#define USB_PID 0x4002 // bumped so Windows re-reads the descriptors instead of using a cached result
#define USB_BCD 0x0100

// Vendor request code the host uses to fetch the MS OS 2.0 descriptor (must match the BOS entry).
#define VENDOR_REQUEST_MICROSOFT 0x01

enum { ITF_NUM_VENDOR = 0, ITF_NUM_TOTAL };

#define EPNUM_VENDOR_OUT 0x01
#define EPNUM_VENDOR_IN  0x81
#define VENDOR_EP_SIZE   64 // full-speed bulk max packet size

// ---------------------------------------------------------------------------
// Device descriptor
// ---------------------------------------------------------------------------
static tusb_desc_device_t const desc_device = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0210, // >= 2.01 so the host asks for the BOS descriptor (needed for WinUSB auto-bind)
    .bDeviceClass       = 0x00,   // class is defined per interface
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .bcdDevice          = USB_BCD,
    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,
    .bNumConfigurations = 0x01,
};

uint8_t const *tud_descriptor_device_cb(void) {
    return (uint8_t const *)&desc_device;
}

// ---------------------------------------------------------------------------
// Configuration descriptor
// ---------------------------------------------------------------------------
#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_VENDOR_DESC_LEN)

static uint8_t const desc_configuration[] = {
    // config number, interface count, string index, total length, attributes, power (mA)
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00, 100),
    // interface number, string index, EP out, EP in, EP size
    TUD_VENDOR_DESCRIPTOR(ITF_NUM_VENDOR, 4, EPNUM_VENDOR_OUT, EPNUM_VENDOR_IN, VENDOR_EP_SIZE),
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index) {
    (void)index; // only one configuration
    return desc_configuration;
}

// ---------------------------------------------------------------------------
// BOS + Microsoft OS 2.0 descriptors (WinUSB compatible ID + interface GUID)
// ---------------------------------------------------------------------------
#define MS_OS_20_DESC_LEN 0xA2
#define BOS_TOTAL_LEN     (TUD_BOS_DESC_LEN + TUD_BOS_MICROSOFT_OS_DESC_LEN)

static uint8_t const desc_bos[] = {
    // total length, number of device capabilities
    TUD_BOS_DESCRIPTOR(BOS_TOTAL_LEN, 1),
    // MS OS 2.0 platform capability: descriptor length, vendor request code
    TUD_BOS_MS_OS_20_DESCRIPTOR(MS_OS_20_DESC_LEN, VENDOR_REQUEST_MICROSOFT),
};

uint8_t const *tud_descriptor_bos_cb(void) {
    return desc_bos;
}

// Device-level descriptor set (single-interface device): set header + compatible ID "WINUSB" +
// DeviceInterfaceGUIDs = {5C8B6A24-1F1E-4B9D-9A57-3E2C7D4F8A10}.
// Change the GUID if you want your own; it is how PC apps (e.g. WinUSB-based ones) find the device.
static uint8_t const desc_ms_os_20[MS_OS_20_DESC_LEN] = {
    0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x06, 0xA2, 0x00, 0x14, 0x00,
    0x03, 0x00, 0x57, 0x49, 0x4E, 0x55, 0x53, 0x42, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x84, 0x00, 0x04, 0x00, 0x07, 0x00,
    0x2A, 0x00, 0x44, 0x00, 0x65, 0x00, 0x76, 0x00, 0x69, 0x00, 0x63, 0x00,
    0x65, 0x00, 0x49, 0x00, 0x6E, 0x00, 0x74, 0x00, 0x65, 0x00, 0x72, 0x00,
    0x66, 0x00, 0x61, 0x00, 0x63, 0x00, 0x65, 0x00, 0x47, 0x00, 0x55, 0x00,
    0x49, 0x00, 0x44, 0x00, 0x73, 0x00, 0x00, 0x00, 0x50, 0x00, 0x7B, 0x00,
    0x35, 0x00, 0x43, 0x00, 0x38, 0x00, 0x42, 0x00, 0x36, 0x00, 0x41, 0x00,
    0x32, 0x00, 0x34, 0x00, 0x2D, 0x00, 0x31, 0x00, 0x46, 0x00, 0x31, 0x00,
    0x45, 0x00, 0x2D, 0x00, 0x34, 0x00, 0x42, 0x00, 0x39, 0x00, 0x44, 0x00,
    0x2D, 0x00, 0x39, 0x00, 0x41, 0x00, 0x35, 0x00, 0x37, 0x00, 0x2D, 0x00,
    0x33, 0x00, 0x45, 0x00, 0x32, 0x00, 0x43, 0x00, 0x37, 0x00, 0x44, 0x00,
    0x34, 0x00, 0x46, 0x00, 0x38, 0x00, 0x41, 0x00, 0x31, 0x00, 0x30, 0x00,
    0x7D, 0x00, 0x00, 0x00, 0x00, 0x00,
};

_Static_assert(sizeof(desc_ms_os_20) == MS_OS_20_DESC_LEN, "MS OS 2.0 descriptor length mismatch");

// Answers the host's vendor request for the MS OS 2.0 descriptor.
bool tud_vendor_control_xfer_cb(uint8_t rhport, uint8_t stage, tusb_control_request_t const *request) {
    if (stage != CONTROL_STAGE_SETUP) return true; // nothing to do for the later stages

    if (request->bmRequestType_bit.type == TUSB_REQ_TYPE_VENDOR &&
        request->bRequest == VENDOR_REQUEST_MICROSOFT &&
        request->wIndex == 7) { // 7 = MS_OS_20_DESCRIPTOR_INDEX
        uint16_t total_len;
        memcpy(&total_len, desc_ms_os_20 + 8, 2); // wTotalLength in the set header
        return tud_control_xfer(rhport, request, (void *)(uintptr_t)desc_ms_os_20, total_len);
    }
    return false; // stall anything else
}

// ---------------------------------------------------------------------------
// String descriptors
// ---------------------------------------------------------------------------
enum { STRID_LANGID = 0, STRID_MANUFACTURER, STRID_PRODUCT, STRID_SERIAL, STRID_INTERFACE };

static char const *const string_desc_arr[] = {
    (const char[]){0x09, 0x04}, // 0: English (US)
    "Calc2PC",                  // 1: manufacturer
    "Calc2PC Bridge",           // 2: product
    NULL,                       // 3: serial, filled from the Pico's unique board ID
    "Calc2PC Bulk",             // 4: vendor interface
};

static uint16_t desc_str[32 + 1]; // UTF-16 buffer: up to 31 chars + header

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid;
    size_t chr_count;

    if (index == STRID_LANGID) {
        memcpy(&desc_str[1], string_desc_arr[0], 2);
        chr_count = 1;
    } else {
        if (index >= sizeof(string_desc_arr) / sizeof(string_desc_arr[0])) return NULL;

        char serial[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
        const char *str = string_desc_arr[index];
        if (index == STRID_SERIAL) {
            pico_get_unique_board_id_string(serial, sizeof(serial));
            str = serial;
        }

        chr_count = strlen(str);
        if (chr_count > 31) chr_count = 31;
        for (size_t i = 0; i < chr_count; i++) {
            desc_str[1 + i] = (uint16_t)(uint8_t)str[i]; // ASCII -> UTF-16
        }
    }

    // first word: length in bytes (including this header) | descriptor type
    desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * chr_count + 2));
    return desc_str;
}