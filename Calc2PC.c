#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "btstack.h"
#include "bridge.h" //should be generated from bridge.gatt
#include "tusb.h" // connection to calculator via raw bulk.
#include "pico/multicore.h" //core 0 for USB, core 1 for BTstack
#include "pico/util/queue.h" // for circular buffer


#define CHUNK_CAP 64
typedef struct {
    uint8_t len;
    uint8_t data[CHUNK_CAP];
} chunk_t;

static queue_t usb_to_ble_q;
static queue_t ble_to_usb_q;
#define QUEUE_CAP 64
static volatile bool link_ready = false; // true if computer is connected and subscribed


static uint8_t advertisement_data[] = {
    0x02, BLUETOOTH_DATA_TYPE_FLAGS, 0x06, // Flags, LE general discoverable, BR/EDR not supported
    0x0c, BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME,
    'C', 'a', 'l', 'c', '2', 'P', 'C', '_', 'B', 'L', 'E',
};

static btstack_packet_callback_registration_t hci_event_cb;
static volatile hci_con_handle_t connection_handle = HCI_CON_HANDLE_INVALID;
static volatile bool notify_enabled = false;
static volatile bool flush_usb_to_ble = false;
static btstack_packet_callback_registration_t sm_event_callback_registration;

static uint32_t core1_stack[2048]; // 8KB stack for core 1

// core 1, bluetooth

static void update_link_ready(void) {
    link_ready = notify_enabled && connection_handle != HCI_CON_HANDLE_INVALID;
}

static void sm_packet_handler(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size) {
    (void)channel;
    (void)size;
    if (packet_type != HCI_EVENT_PACKET) return;

    switch (hci_event_packet_get_type(packet)) {
        case SM_EVENT_JUST_WORKS_REQUEST: {
            hci_con_handle_t handle = sm_event_just_works_request_get_handle(packet);
            printf("[BT] Just Works pairing requested on handle 0x%04X. Accepting...\n", handle);
            sm_just_works_confirm(handle);
            break;
        }
        case SM_EVENT_PAIRING_COMPLETE:
            if (sm_event_pairing_complete_get_status(packet) == ERROR_CODE_SUCCESS) {
                printf("[BT] Pairing completed successfully.\n");
            } else {
                printf("[BT] Pairing failed with status: %02X\n", sm_event_pairing_complete_get_status(packet));
            }
            break;
        default:
            break;
    } 
    // note to self: don't freak out if windows disconnects, it expects an app to subscribe.
}

static void packet_handler(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size) {
    (void)channel;
    (void)size;
    if (packet_type != HCI_EVENT_PACKET) return;

    switch (hci_event_packet_get_type(packet)) {
        case BTSTACK_EVENT_STATE:
            if (btstack_event_state_get_state(packet) == HCI_STATE_WORKING) {
                printf("[BT] BTstack up and running.\n");
                // start advertising
                gap_advertisements_set_data(sizeof(advertisement_data), advertisement_data);
                gap_advertisements_enable(1);
            }
            break;
        case HCI_EVENT_DISCONNECTION_COMPLETE:
            connection_handle = HCI_CON_HANDLE_INVALID;
            notify_enabled = false;
            flush_usb_to_ble = true;
            update_link_ready();
            //print reason for disconnection
            uint8_t reason = hci_event_disconnection_complete_get_reason(packet);
            printf("[BT] Disconnection reason: %02X\n", reason);
            printf("[BT] Disconnected. readvertising...\n");
            gap_advertisements_enable(1);
            break;
        case HCI_EVENT_LE_META:
            if (hci_event_le_meta_get_subevent_code(packet) != HCI_SUBEVENT_LE_CONNECTION_COMPLETE) break;
            connection_handle = hci_subevent_le_connection_complete_get_connection_handle(packet);
            update_link_ready();
            printf("[BT] Connected. Handle: %04X\n", connection_handle);
            break;
        case HCI_EVENT_GATTSERVICE_META:
            printf("[BT] GATT Service Event\n");
            break;
        case HCI_EVENT_TRANSPORT_PACKET_SENT:
        case HCI_EVENT_NUMBER_OF_COMPLETED_PACKETS:
            break;
        default:
            printf("[BT] Event: %02X\n", hci_event_packet_get_type(packet));
            break;
    }
}
// split writes to chunks and hand to core 0.

static int att_write_callback(hci_con_handle_t con_handle, // ai polished
    uint16_t attribute_handle, uint16_t transaction_mode,
    uint16_t offset, uint8_t *buffer, uint16_t buffer_size) {
    if (transaction_mode == ATT_TRANSACTION_MODE_CANCEL ||
        transaction_mode == ATT_TRANSACTION_MODE_VALIDATE) return 0;

    connection_handle = con_handle;

    switch (attribute_handle) {
    case ATT_CHARACTERISTIC_78bb167d_4a9a_4f36_8b30_03887a6e9f7f_01_CLIENT_CONFIGURATION_HANDLE:
        if (buffer == NULL || buffer_size < 2) {
            printf("[BT] Invalid client configuration write, buffer size %u\n", buffer_size);
            return 0;
        }
        {
            uint16_t cfg = little_endian_read_16(buffer, 0);
            notify_enabled = (cfg == GATT_CLIENT_CHARACTERISTICS_CONFIGURATION_NOTIFICATION);
            update_link_ready();
            printf("[BT] Notify enabled: %s\n", notify_enabled ? "true" : "false");
        }
        return 0;

    case ATT_CHARACTERISTIC_78bb167d_4a9a_4f36_8b30_03887a6e9f7e_01_VALUE_HANDLE: {
        if (buffer == NULL || buffer_size == 0) {
            printf("[BT] RX write has no data to process\n");
            return 0;
        }
        (void)offset; // byte stream: chunks are appended in arrival order

        uint16_t pos = 0;
        while (pos < buffer_size) {
            chunk_t c;
            c.len = (uint8_t)((buffer_size - pos) < CHUNK_CAP ? (buffer_size - pos) : CHUNK_CAP);
            memcpy(c.data, &buffer[pos], c.len);
            if (!queue_try_add(&ble_to_usb_q, &c)) {
                printf("[ERR] BLE->USB queue full, dropped %u bytes\n", (unsigned)(buffer_size - pos));
                break;
            }
            pos = (uint16_t)(pos + c.len);
        }

        printf("[BT] Received data: %u bytes: \"", buffer_size);
        for (uint16_t i = 0; i < buffer_size; i++) {
            uint8_t ch = buffer[i];
            if (ch == '\n')      printf("\\n");
            else if (ch == '\r') printf("\\r");
            else if (ch == '\t') printf("\\t");
            else if (ch >= 0x20 && ch <= 0x7E) putchar((int)ch);
            else                 printf("\\x%02X", (unsigned)ch);
        }
        printf("\"\n");
        return 0;
    }

    default:
        printf("[BT] Write request for handle %04X, mode %u, offset %u, data: ",
               attribute_handle, transaction_mode, offset);
        if (buffer != NULL && buffer_size > 0) {
            printf_hexdump(buffer, buffer_size);
        } else {
            printf("no data to process\n");
        }
        return 0;
    }
}

static uint16_t att_read_callback(hci_con_handle_t con_handle,
                                  uint16_t att_handle,
                                  uint16_t offset,
                                  uint8_t *buffer,
                                  uint16_t buffer_size) {
    (void)con_handle;

    if (att_handle == ATT_CHARACTERISTIC_78bb167d_4a9a_4f36_8b30_03887a6e9f7f_01_CLIENT_CONFIGURATION_HANDLE) {
        uint8_t cccd[2] = { notify_enabled ? 0x01 : 0x00, 0x00 };
        uint16_t len = att_read_callback_handle_blob(cccd, sizeof(cccd), offset, buffer, buffer_size);
        printf("[BT] Read request for CCCD handle %04X, offset %u, buffer size %u, returned length %u\n", att_handle, offset, buffer_size, len);
        
        return len;
    }
    printf("[BT] Read request for handle %04X, offset %u, buffer size %u - No data to read\n", att_handle, offset, buffer_size);

    return 0;
}

static void service_usb_to_ble(void) {
    static chunk_t pending;
    static uint8_t pending_offset = 0;
    static bool has_pending = false;

    if (flush_usb_to_ble){
        flush_usb_to_ble = false;
        has_pending = false;
        chunk_t dummy;
        while (queue_try_remove(&usb_to_ble_q, &dummy)) {}
    }
    if (!link_ready) return;

    if (!has_pending) {
        if (!queue_try_remove(&usb_to_ble_q, &pending)) return;
        pending_offset = 0;
        has_pending = true;
    }

    async_context_t *context = cyw43_arch_async_context();
    async_context_acquire_lock_blocking(context);
    hci_con_handle_t con_handle = connection_handle;
    if (con_handle != HCI_CON_HANDLE_INVALID && att_server_can_send_packet_now(con_handle)) {
        uint16_t mtu = att_server_get_mtu(con_handle);
        uint16_t chunk_len = mtu > 3 ? (uint16_t)(mtu - 3) : 20;
        uint16_t remaining = (uint16_t)(pending.len - pending_offset);
        if (chunk_len > remaining) chunk_len = remaining;
        uint8_t status = att_server_notify(con_handle,
            ATT_CHARACTERISTIC_78bb167d_4a9a_4f36_8b30_03887a6e9f7f_01_VALUE_HANDLE,
            &pending.data[pending_offset], chunk_len);
        if (status == ERROR_CODE_SUCCESS) {
            pending_offset = (uint8_t)(pending_offset + chunk_len);
            if (pending_offset >= pending.len) {
                has_pending = false;
            }
        } else {
            printf("[ERR] Failed to send notification, status: %02X\n", status);
        }
    }
    async_context_release_lock(context);
}

static void core1_entry(void) {
    if (cyw43_arch_init()) {
        printf("[ERR] Wi-Fi init failed\n");
        while (true) tight_loop_contents();
    }
    l2cap_init();
    sm_init();
    sm_set_io_capabilities(IO_CAPABILITY_NO_INPUT_NO_OUTPUT);
    sm_set_authentication_requirements(SM_AUTHREQ_BONDING);
    sm_event_callback_registration.callback = &sm_packet_handler;
    sm_add_event_handler(&sm_event_callback_registration);
    att_server_init(profile_data, att_read_callback, att_write_callback);
    hci_event_cb.callback = &packet_handler;
    hci_add_event_handler(&hci_event_cb);
    hci_power_control(HCI_POWER_ON);
    printf("[INFO] Wireless init succeeded\n");
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);

    while (true) {
        cyw43_arch_poll();
        service_usb_to_ble();
        sleep_ms(1);
    }
}
    

// core 0, USB

void tud_mount_cb(void) {
    printf("[USB] Connected.\n");
}
void tud_umount_cb(void) {
    printf("[USB] Disconnected.\n");
}

static void service_usb_rx(void) {
    chunk_t c;
    while (tud_vendor_available()) {
        if (!link_ready) {
            tud_vendor_read(c.data, CHUNK_CAP);
            continue;
        }
        if (queue_is_full(&usb_to_ble_q)) {
            break; // drop data if queue is full
        }
        uint32_t read = tud_vendor_read(c.data, CHUNK_CAP);
        if (read == 0) break;
        c.len = (uint8_t)read;
        queue_try_add(&usb_to_ble_q, &c);
    }
}

static void service_usb_tx (void) {
    static chunk_t pending;
    static uint8_t pending_offset = 0;
    static bool has_pending = false;

    while (true) {
        if (!has_pending) {
            if (!queue_try_remove(&ble_to_usb_q, &pending)) break;
            pending_offset = 0;
            has_pending = true;
        }

        if (!tud_vendor_mounted()) {
            has_pending = false;
            continue;
        }
        uint32_t room = tud_vendor_write_available();
        if (room == 0) {
            break;
        }
        uint16_t remaining = (uint16_t)(pending.len - pending_offset);
        uint16_t accepted = tud_vendor_write(&pending.data[pending_offset], remaining < room ? remaining : room);
        pending_offset = (uint8_t)(pending_offset + accepted);
        if (pending_offset >= pending.len) {
            has_pending = false;
        } else {
            break;
        }
    }
    tud_vendor_write_flush();
}

int main()
{
    stdio_init_all();
    sleep_ms(2000); // Wait for USB to be ready
    
    multicore_lockout_victim_init(); // pause core 0 if core 1 is writing flash

    queue_init(&usb_to_ble_q, sizeof(chunk_t), QUEUE_CAP);
    queue_init(&ble_to_usb_q, sizeof(chunk_t), QUEUE_CAP);

    multicore_launch_core1_with_stack(core1_entry, core1_stack, sizeof(core1_stack));

    tusb_init();
    while (true) {
        tud_task();
        service_usb_rx();
        service_usb_tx();
        sleep_ms(1);
    }
}
