#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "btstack.h"
#include "bridge.h" //should be generated from bridge.gatt

#define RX_BUFFER_CAP 256
static uint8_t rx_buf[RX_BUFFER_CAP];
static volatile size_t rx_buf_len = 0;
static volatile bool rx_ready = false;

static uint8_t advertisement_data[] = {
    0x02, BLUETOOTH_DATA_TYPE_FLAGS, 0x06, // Flags, LE general discoverable, BR/EDR not supported
    0x0c, BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME,
    'C', 'a', 'l', 'c', '2', 'P', 'C', '_', 'B', 'L', 'E',
};

static btstack_packet_callback_registration_t hci_event_cb;
static hci_con_handle_t connection_handle = HCI_CON_HANDLE_INVALID;
static bool notify_enabled = false;
static btstack_packet_callback_registration_t sm_event_callback_registration;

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
    // Windows, stop disconnecting, dammit
    // maybe if i simply download nrf connect...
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
            //print reason for disconnection
            uint8_t reason = hci_event_disconnection_complete_get_reason(packet);
            printf("[BT] Disconnection reason: %02X\n", reason);
            printf("[BT] Disconnected. readvertising...\n");
            gap_advertisements_enable(1);
            break;
        case HCI_EVENT_LE_META:
            if (hci_event_le_meta_get_subevent_code(packet) != HCI_SUBEVENT_LE_CONNECTION_COMPLETE) break;
            connection_handle = hci_subevent_le_connection_complete_get_connection_handle(packet);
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

static int att_write_callback(hci_con_handle_t con_handle, 
    uint16_t attribute_handle, uint16_t transaction_mode,
    uint16_t offset, uint8_t *buffer, uint16_t buffer_size) {
    if (transaction_mode == ATT_TRANSACTION_MODE_CANCEL) return 0;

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
            printf("[BT] Notify enabled: %s\n", notify_enabled ? "true" : "false");
        }
        return 0;

    case ATT_CHARACTERISTIC_78bb167d_4a9a_4f36_8b30_03887a6e9f7e_01_VALUE_HANDLE:
        if (buffer == NULL || buffer_size == 0) {
            printf("[BT] RX write has no data to process\n");
            return 0;
        }
        if ((size_t)offset + (size_t)buffer_size > RX_BUFFER_CAP) {
            printf("[ERR] Buffer overflow attempt: offset %u, buffer size %u, RX_BUFFER_CAP %u\n", offset, buffer_size, RX_BUFFER_CAP);
            return 0;
        }
        if (offset == 0) {
            rx_buf_len = 0;
        }
        memcpy(&rx_buf[offset], buffer, buffer_size);
        if ((size_t)offset + (size_t)buffer_size > rx_buf_len) {
            rx_buf_len = (size_t)offset + (size_t)buffer_size;
        }
        rx_ready = true;
        printf("[BT] Received data: %u bytes: ", buffer_size);
        printf_hexdump(buffer, buffer_size);

        if (notify_enabled && connection_handle != HCI_CON_HANDLE_INVALID) {
            uint16_t echo_len = (uint16_t)rx_buf_len;
            att_server_notify(connection_handle, ATT_CHARACTERISTIC_78bb167d_4a9a_4f36_8b30_03887a6e9f7f_01_VALUE_HANDLE, rx_buf, echo_len);
        }
        return 0;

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
/*
static uint16_t att_read_callback(hci_con_handle_t con_handle, uint16_t attribute_handle, uint16_t offset, uint8_t *buffer, uint16_t buffer_size) {
    (void)con_handle;

    (void)offset;
    (void)buffer;
    (void)buffer_size;

    if (attribute_handle == 0x0000 ||  buffer == NULL || buffer_size == 0) {
        printf("[BT] Read request for handle %04X, offset %u, buffer status %u, buffer size %u - No data to read\n", attribute_handle, offset, buffer != NULL, buffer_size);
        return 0; // No data to read
    }
    printf("[BT] Read request for handle %04X, offset %u, buffer status %u, buffer size %u\n", attribute_handle, offset, buffer != NULL, buffer_size);
    if (attribute_handle == ATT_CHARACTERISTIC_78bb167d_4a9a_4f36_8b30_03887a6e9f7f_01_VALUE_HANDLE) {
        uint16_t cfg = notify_enabled ? GATT_CLIENT_CHARACTERISTICS_CONFIGURATION_NOTIFICATION : 0;
        return att_read_callback_handle_little_endian_16(cfg, offset, buffer, buffer_size);
    }

    return 0;
}
*/
//the following read callback is patched by AI given my research.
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

int main()
{
    stdio_init_all();
    sleep_ms(2000); // Wait for USB to be ready
    // Initialize the Wi-Fi chip
    if (cyw43_arch_init()) {
        printf("[ERR] Wi-Fi init failed\n");
        return -1;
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
    printf("[INFO] wireless init succeeded\n");
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    /*
    uint32_t tick = 0;
    while (true) {
        printf("[DEBUG] Debug tick: %lu\n", (unsigned long)tick++);
        sleep_ms(1000);
    }
    */
   while (true) {
        cyw43_arch_poll();
        sleep_ms(10);
   }
}
