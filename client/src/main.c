// Calc2PC - calculator-side USB host and message buffering.
// USB code heavily based on AI generated code.
// input box code basically made by AI
// new addition: author grouping. added by AI, idea and fixes from me

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <usbdrvce.h>
#include <sys/timers.h>
#include <time.h>
#include <tice.h>
#include <graphics.h>

#define USB_VID 0xCAFE // matches usb_descriptors.c; PID is not checked

#define EP_OUT  (USB_HOST_TO_DEVICE | 1) // 0x01
#define EP_IN   (USB_DEVICE_TO_HOST | 1) // 0x81
#define EP_SIZE 64

#define LINE_CAP 256      // must exceed the gateway's max_len (240) so a message is never split
#define MESSAGE_COUNT 50  // unread messages kept; the oldest is dropped when full
#define TIMESTAMP_CAP 9   // HH:MM:SS plus the terminating NUL
#define AUTHOR_NAME_CAP 33
#define GROUP_WINDOW_SECONDS (8UL * 60UL)
#define SECONDS_PER_DAY (24UL * 60UL * 60UL)
#define TYPING_TIMEOUT_TICKS (10UL * CLOCKS_PER_SEC)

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
static char typing_users[LINE_CAP];
static clock_t typing_updated_at;
static bool dirty = true;
static char messages[MESSAGE_COUNT][LINE_CAP];
static char message_timestamps[MESSAGE_COUNT][TIMESTAMP_CAP];
static uint8_t message_head, message_tail, message_used;
static uint8_t message_unread; // messages that have not been displayed due to history mode

static void ring_push(const char *text, size_t len) {
    if (len > LINE_CAP - 1)
        len = LINE_CAP - 1;

    if (message_used == MESSAGE_COUNT) {
        message_head = (message_head + 1) % MESSAGE_COUNT;
        message_used--;
        if (message_unread > message_used)
            message_unread = message_used;
    }
    memcpy(messages[message_tail], text, len);
    messages[message_tail][len] = '\0';
    if (len >= 11 && text[0] == '[' && text[9] == ']' && text[10] == '|') {
        memcpy(message_timestamps[message_tail], text + 1, TIMESTAMP_CAP - 1);
        message_timestamps[message_tail][TIMESTAMP_CAP - 1] = '\0';
    } else {
        message_timestamps[message_tail][0] = '\0';
    }
    message_tail = (message_tail + 1) % MESSAGE_COUNT;
    message_used++;
    message_unread++;
}

static void buffer_message(void) {
    static const char typing_prefix[] = "TYPING|";
    if (line_len >= sizeof(typing_prefix) - 1u &&
        memcmp(line_buf, typing_prefix, sizeof(typing_prefix) - 1u) == 0) {
        size_t users_len = line_len - (sizeof(typing_prefix) - 1u);
        memcpy(typing_users, line_buf + sizeof(typing_prefix) - 1u, users_len);
        typing_users[users_len] = '\0';
        typing_updated_at = clock();
        dirty = true;
    } else {
        ring_push(line_buf, line_len);
    }
    line_len = 0;
}

//static char current_group_author[AUTHOR_NAME_CAP];
//static uint32_t current_group_start_seconds;
//static bool current_group_active;
static void local_message(const char *text) {
    ring_push(text, strlen(text));
}

// author grouping state
typedef struct {
    char author[AUTHOR_NAME_CAP];
    uint32_t start_seconds;
    bool active;
} group_t;

// Retrieve the oldest complete received message; returns false when empty.
static group_t live_group;

// find oldest message not displayed, return false if none
// message stays in ring buffer.
bool message_get(char *dest, size_t capacity, char *timestamp, size_t timestamp_capacity) {
    if (!dest || !capacity || !timestamp || !timestamp_capacity || !message_unread)
        return false;
    uint8_t idx = (uint8_t)((message_head + message_used - message_unread) % MESSAGE_COUNT);
    size_t len = strlen(messages[idx]);
    if (len >= capacity)
        len = capacity - 1;
    memcpy(dest, messages[idx], len);
    dest[len] = '\0';
    size_t timestamp_len = strlen(message_timestamps[idx]);
    if (timestamp_len >= timestamp_capacity)
        timestamp_len = timestamp_capacity - 1;
    memcpy(timestamp, message_timestamps[idx], timestamp_len);
    timestamp[timestamp_len] = '\0';
    message_unread--;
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
// ---------------------------------------------------------------------------
// Display and message input
// ---------------------------------------------------------------------------

#define LOG_ROWS ((int)TEXT_ROWS - 1)
#define INPUT_CAP 64u // send_message() accepts at most 63 payload bytes
#define INPUT_MARGIN 4
#define INPUT_PAD_X 4
#define INPUT_PAD_Y 3
#define INPUT_COLS ((unsigned)(LCD_W - 2 * INPUT_MARGIN - 2 * INPUT_PAD_X - 2 * CELL_W) / CELL_W)

static char log_buf[LOG_ROWS][TEXT_COLS + 1];

static char input_buf[INPUT_CAP];
static size_t input_len;
static size_t input_pos; //  cursor, 0-input_len
static bool alpha_mode = true;

// history viewing, snapshot of the message ring buf, put into view_buf when mode is history
#define VIEW_MAX_ROWS (MESSAGE_COUNT * ((LINE_CAP + TEXT_COLS - 1) / TEXT_COLS))
static char view_buf[VIEW_MAX_ROWS][TEXT_COLS + 1];
static unsigned view_message_start[MESSAGE_COUNT];
static unsigned view_message_height[MESSAGE_COUNT];
static char view_message_timestamps[MESSAGE_COUNT][TIMESTAMP_CAP];
static unsigned view_messages;
static unsigned view_rows;
static unsigned view_offset; // pos of rows scrolled back from the bottom
static unsigned view_selected;
static unsigned view_new; // number of new messages since entering history mode
static bool view_mode; // history mode

// Same CE key-to-character mapping used by the text-only implementation.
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

typedef void (*row_fn)(const char *text, size_t len);

static void view_push_row(const char *text, size_t len) {
    if (view_rows >= VIEW_MAX_ROWS)
        return;
    if (len > TEXT_COLS)
        len = TEXT_COLS;
    memcpy(view_buf[view_rows], text, len);
    view_buf[view_rows][len] = '\0';
    view_rows++;
}

static void emit_wrapped(const char *text, row_fn push) {
    size_t len = strlen(text);
    while (len) {
        size_t n = len > TEXT_COLS ? TEXT_COLS : len;
        push(text, n);
        text += n;
        len -= n;
    }
}

static void log_push_row(const char *text, size_t len) {
    if (len > TEXT_COLS)
        len = TEXT_COLS;
    memmove(log_buf[0], log_buf[1], sizeof(log_buf) - sizeof(log_buf[0]));
    memcpy(log_buf[LOG_ROWS - 1], text, len);
    log_buf[LOG_ROWS - 1][len] = '\0';
}

static bool timestamp_to_seconds(const char *timestamp, uint32_t *seconds) {
    if (!timestamp || strlen(timestamp) != TIMESTAMP_CAP - 1 ||
        timestamp[2] != ':' || timestamp[5] != ':')
        return false;

    for (size_t i = 0; i < TIMESTAMP_CAP - 1; i++) {
        if (i != 2 && i != 5 && (timestamp[i] < '0' || timestamp[i] > '9'))
            return false;
    }

    uint32_t hours = (uint32_t)(timestamp[0] - '0') * 10u + (uint32_t)(timestamp[1] - '0');
    uint32_t minutes = (uint32_t)(timestamp[3] - '0') * 10u + (uint32_t)(timestamp[4] - '0');
    uint32_t secs = (uint32_t)(timestamp[6] - '0') * 10u + (uint32_t)(timestamp[7] - '0');
    if (hours > 23 || minutes > 59 || secs > 59)
        return false;

    *seconds = hours * 3600u + minutes * 60u + secs;
    return true;
}

static void display_received_message(char *message, const char *timestamp, group_t *group, row_fn push) {
    uint32_t current_seconds;
    bool has_timestamp_prefix = strlen(message) >= 11 &&
        message[0] == '[' && message[9] == ']' && message[10] == '|';
    if (!has_timestamp_prefix) {
        group->active = false;
        emit_wrapped(message, push);
        return;
    }
    if (!timestamp_to_seconds(timestamp, &current_seconds)) {
        group->active = false;
        emit_wrapped(message + 11, push);
        return;
    }

    char *author = message + 11;
    char *content = strchr(author, '|');
    if (!content) {
        group->active = false;
        emit_wrapped(author, push);
        return;
    }

    size_t author_len = (size_t)(content - author);
    if (!author_len || author_len >= AUTHOR_NAME_CAP) {
        group->active = false;
        emit_wrapped(author, push);
        return;
    }

    bool same_author = group->active &&
        strlen(group->author) == author_len &&
        memcmp(group->author, author, author_len) == 0;
    uint32_t elapsed = (current_seconds + SECONDS_PER_DAY -
                        group->start_seconds) % SECONDS_PER_DAY;
    if (same_author && elapsed <= GROUP_WINDOW_SECONDS) {
        memmove(author, content + 1, strlen(content + 1) + 1);
    } else {
        memcpy(group->author, author, author_len);
        group->author[author_len] = '\0';
        group->start_seconds = current_seconds;
        group->active = true;
    }
    emit_wrapped(message + 11, push);
}

// message that arrived, goes to live log
static void display_live(char *message, const char *timestamp) {
    display_received_message(message, timestamp, &live_group, log_push_row);
    if (view_mode) {
        view_new++;
    }
    dirty = true;
}

static unsigned visible_rows(void);
static void view_ensure_selected_visible(void);

// snapshot ring buf to view_buf, rerunning same grouping from oldest message.
static void view_enter(void) {
    group_t g;
    char msg[LINE_CAP];
    memset(&g, 0, sizeof(g));
    view_messages = 0;
    view_rows = 0;
    uint8_t shown = (uint8_t)(message_used - message_unread);
    for (uint8_t i = 0; i < shown; i++) {
        uint8_t idx = (uint8_t)((message_head + i) % MESSAGE_COUNT);
        memcpy(msg, messages[idx], strlen(messages[idx]) + 1);
        unsigned message_index = view_messages++;
        view_message_start[message_index] = view_rows;
        size_t timestamp_len = strlen(message_timestamps[idx]);
        if (timestamp_len >= TIMESTAMP_CAP)
            timestamp_len = TIMESTAMP_CAP - 1u;
        memcpy(view_message_timestamps[message_index], message_timestamps[idx], timestamp_len);
        view_message_timestamps[message_index][timestamp_len] = '\0';
        display_received_message(msg, message_timestamps[idx], &g, view_push_row);
        view_message_height[message_index] = view_rows - view_message_start[message_index];
    }
    view_offset = 0;
    view_new = 0;
    view_selected = view_messages ? view_messages - 1u : 0u;
    view_mode = view_rows != 0;
    if (view_mode)
        view_ensure_selected_visible();
}

static void view_exit(void) {
    view_mode = false;
    view_offset = 0;
}

static void view_up(void) {
    if (view_selected) {
        view_selected--;
        view_ensure_selected_visible();
    }
}

static void view_down(void) {
    if (view_selected + 1u < view_messages) {
        view_selected++;
        view_ensure_selected_visible();
    } else {
        view_exit();
    }
}

// The input box grows by one CELL_H row whenever the text wraps.
// Include the cursor cell so it always has a valid position after the last char.
static unsigned input_rows(void) {
    unsigned rows = (unsigned)(input_len + 1u + INPUT_COLS - 1u) / INPUT_COLS;
    return rows ? rows : 1u;
}

static int input_box_y(void) {
    unsigned h = input_rows() * CELL_H + 2u * INPUT_PAD_Y + 2u;
    return (int)LCD_H - (int)h - INPUT_MARGIN;
}

static unsigned visible_rows(void) {
    int box_y = input_box_y();
    unsigned available_rows = box_y > (int)(2u * CELL_H)
        ? (unsigned)(box_y / (int)CELL_H) - 2u : 0u;
    return available_rows > LOG_ROWS ? LOG_ROWS : available_rows;
}

static void view_ensure_selected_visible(void) {
    unsigned visible = visible_rows();
    unsigned max_offset = view_rows > visible ? view_rows - visible : 0u;
    unsigned start = view_message_start[view_selected];
    unsigned height = view_message_height[view_selected];
    unsigned first_visible = max_offset - view_offset;
    unsigned visible_end = view_rows - view_offset;

    if (height >= visible) {
        if (start < first_visible && start <= max_offset)
            view_offset = max_offset - start;
    } else {
        if (start < first_visible)
            view_offset = max_offset - start;
        visible_end = view_rows - view_offset;
        if (start + height > visible_end)
            view_offset = view_rows - (start + height);
    }
}

static void render_input_box(void) {
    int y = input_box_y();
    int h = (int)(input_rows() * CELL_H + 2u * INPUT_PAD_Y + 2u);
    int text_x = INPUT_MARGIN + INPUT_PAD_X;
    int text_y = y + INPUT_PAD_Y + 1;
    int chars_x = text_x + (int)CELL_W * 2;

    lcd4_draw_rect(lcd4_draw, INPUT_MARGIN, y,
                   (int)LCD_W - 2 * INPUT_MARGIN, h, 15, 3);
    lcd4_draw_text(lcd4_draw, text_x, text_y, ">");

    for (size_t i = 0; i < input_len; i++) {
        unsigned row = (unsigned)i / INPUT_COLS;
        unsigned col = (unsigned)i % INPUT_COLS;
        draw_glyph6x12_aa(lcd4_draw,
                          chars_x + (int)(col * CELL_W),
                          text_y + (int)(row * CELL_H),
                          input_buf[i]);
    }

    unsigned cursor_row = (unsigned)input_pos / INPUT_COLS;
    unsigned cursor_col = (unsigned)input_pos % INPUT_COLS;
    if (!view_mode)
        lcd4_xor_rect(lcd4_draw,
                      chars_x + (int)(cursor_col * CELL_W),
                      text_y + (int)(cursor_row * CELL_H),
                      6, 12);
}

static void render(void) {
    unsigned v_rows = visible_rows();

    lcd4_clear(lcd4_draw, 0);

    // Connection status at top-left, input mode at top-right.
    lcd4_draw_text(lcd4_draw, 0, 0,
                   device_ready ? "Connected" : "Disconnected");
    // xor highlight the connection status to denote that it is an indicator
    lcd4_xor_rect(lcd4_draw, 0, 0, (int)(strlen(device_ready ? "Connected" : "Disconnected") * CELL_W), CELL_H);
    const char *mode_text = alpha_mode ? "A" : "1";
    int mode_x = (int)LCD_W - (int)(strlen(mode_text) * CELL_W);
    lcd4_draw_text(lcd4_draw, mode_x, 0, mode_text);
    lcd4_xor_rect(lcd4_draw, mode_x - 1u, 0, CELL_W + 2u, CELL_H);

    if (view_mode) {
        char label[32] = "History";
        if (view_new) {
            size_t n = strlen(label);
            label[n++] = ' ';
            label[n++] = '+';
            if (view_new >= 99) {
                label[n++] = '9';
                label[n++] = '9';
                label[n++] = '+';
            } else {
                if (view_new >= 10) {
                    label[n++] = (char)('0' + (view_new / 10u));
                }
                label[n++] = (char)('0' + (view_new % 10u));
            }
            memcpy(label + n, " new", 5);
        }
        size_t label_len = strlen(label);
        const char *timestamp = view_message_timestamps[view_selected];
        if (timestamp[0]) {
            label[label_len++] = ' ';
            size_t timestamp_len = strlen(timestamp);
            memcpy(label + label_len, timestamp, timestamp_len);
            label[label_len + timestamp_len] = '\0';
        }
        lcd4_draw_text(lcd4_draw, 104, 0, label);
    }
    const char (*rows)[TEXT_COLS + 1] = view_mode ? view_buf : log_buf;
    int end = view_mode ? (int)view_rows - (int)view_offset : (int)LOG_ROWS;
    int first_row = end - (int)v_rows;
    for (unsigned r = 0; r < v_rows; r++) {
        int idx = first_row + (int)r;
        if (idx >= 0) {
            int y = (int)(CELL_H * (r + 1u));
            lcd4_draw_text(lcd4_draw, 0, y, rows[idx]);
        }
    }
    if (typing_users[0]) {
        static const char typing_label[] = "Typing: ";
        char typing_row[TEXT_COLS + 1];
        size_t label_len = sizeof(typing_label) - 1u;
        size_t users_len = strlen(typing_users);
        if (users_len > TEXT_COLS - label_len)
            users_len = TEXT_COLS - label_len;
        memcpy(typing_row, typing_label, label_len);
        memcpy(typing_row + label_len, typing_users, users_len);
        typing_row[label_len + users_len] = '\0';
        int typing_y = input_box_y() - (int)CELL_H;
        lcd4_draw_text(lcd4_draw, 0, typing_y, typing_row);
    }
    if (view_mode) {
        int selected_row = (int)view_message_start[view_selected] - first_row;
        if (selected_row >= 0 && (unsigned)selected_row < v_rows) {
            unsigned highlight_rows = view_message_height[view_selected];
            unsigned rows_available = v_rows - (unsigned)selected_row;
            if (highlight_rows > rows_available)
                highlight_rows = rows_available;
            if (highlight_rows) {
                int y = (int)(CELL_H * ((unsigned)selected_row + 1u));
                lcd4_xor_rect(lcd4_draw, 0, y, (int)LCD_W,
                              (int)(highlight_rows * CELL_H));
            }
        }
    }
    render_input_box();
    lcd4_swap();
}

// go up one row in the input box, if possible, else enter history mode
static void cursor_up(void) {
    if (input_pos >= INPUT_COLS) {
        input_pos -= INPUT_COLS;
    } else {
        view_enter();
    }
}

// go down one row in input box.
static void cursor_down(void) {
    if ((input_pos / INPUT_COLS) < (input_len / INPUT_COLS)) {
        input_pos += INPUT_COLS;
        if (input_pos > input_len)
            input_pos = input_len;
    }
}

static void input_send(void) {
    if (!input_len)
        return;

    usb_error_t err = send_message(input_buf, input_len);
    if (err == USB_SUCCESS) {
        char sent_line[INPUT_CAP + 2u];
        sent_line[0] = '>';
        sent_line[1] = ' ';
        memcpy(sent_line + 2, input_buf, input_len);
        sent_line[input_len + 2u] = '\0';
        local_message(sent_line);
        input_len = 0;
        input_pos = 0;
        input_buf[0] = '\0';
    } else {
        local_message(device_ready ? "Send failed." : "Not connected.");
    }
    dirty = true;
}

static void handle_key(sk_key_t key) {
    if (view_mode) {
        if (key == sk_Up) {
            view_up();
        } else if (key == sk_Down) {
            view_down();
        } else if (key == sk_Enter || key == sk_Mode) {
            view_exit();
        } else {
            view_exit();
            handle_key(key); // reprocess key in input mode
            return;
        }
        dirty = true;
        return;
    }
    if (key == sk_Alpha) {
        alpha_mode = !alpha_mode;
    } else if (key == sk_Left) {
        if (input_pos) {
            input_pos--;
        }
    } else if (key == sk_Right) {
        if (input_pos < input_len) {
            input_pos++;
        }
    } else if (key == sk_Up) {
        cursor_up();
    } else if (key == sk_Down) {
        cursor_down();
    } else if (key == sk_Del) {
        if (!input_len) {
            return;
        }
        memmove(input_buf + input_pos - 1, input_buf + input_pos, input_len - input_pos + 1u);
        input_len--;
        input_pos--;
    } else if (key == sk_Enter) {
        input_send();
    } else if (key < sizeof(letter_map)) {
        char c = alpha_mode ? letter_map[key] : number_map[key];
        if (!c || input_len >= INPUT_CAP - 1u) {
            return;
        }
        memmove(input_buf + input_pos + 1, input_buf + input_pos, input_len - input_pos + 1u);
        input_buf[input_pos++] = c;
        input_len++;
    } else {
        return;
    }
    dirty = true;
}

// main loop

int main(void) {
    char msg[LINE_CAP];
    char timestamp[TIMESTAMP_CAP];
    bool shown_ready = false;

    lcd4_begin();
    if (usb_Init(handle_usb_event, NULL, NULL, USB_DEFAULT_INIT_FLAGS) != USB_SUCCESS) {
        usb_Cleanup();
        lcd4_end();
        return 1;
    }
    while (true) {
        sk_key_t key = os_GetCSC();
        if (key == sk_Clear)
            break;
        if (key)
            handle_key(key);
        if (usb_HandleEvents() != USB_SUCCESS) {
            detach();
        }
        poll_incoming();
        while (message_get(msg, sizeof(msg), timestamp, sizeof(timestamp))) {
            display_live(msg, timestamp);
        }
        if (typing_users[0] && clock() - typing_updated_at >= TYPING_TIMEOUT_TICKS) {
            typing_users[0] = '\0';
            dirty = true;
        }
        if (shown_ready != device_ready) {
            shown_ready = device_ready;
            dirty = true;
        }
        if (dirty) {
            render();
            dirty = false;
        }
    }
    detach();
    usb_Cleanup();
    lcd4_end();
    return 0;
}