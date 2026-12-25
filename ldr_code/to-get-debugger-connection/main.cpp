#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "pico/stdlib.h"
#include "hardware/pwm.h"

#include "pico/cyw43_arch.h"
#include "btstack.h"

#include "ldr_rgb.h"

// ============================================================
// RGB LED GPIO pins
// ============================================================
#define RED_LED_GPIO    16
#define GREEN_LED_GPIO  17
#define BLUE_LED_GPIO   18

// ============================================================
// Motor + ButtonGPIO pins
// ============================================================
#define BUTTON_GPIO 19
#define MOTOR_GPIO  20

// ============================================================
// LED Blink and Button Debounce Timing
// ============================================================
#define NOTIFICATION_DURATION_MS 3000
#define BLINK_INTERVAL_MS         500
#define BUTTON_DEBOUNCE_MS         30


// ============================================================
// BLE advertising
// ============================================================
#define APP_AD_FLAGS 0x06

static const uint8_t adv_data[] = {
    // Flags: LE General Discoverable + BR/EDR not supported
    0x02,
    BLUETOOTH_DATA_TYPE_FLAGS,
    APP_AD_FLAGS,

    // Complete local name: "LDR-RGB"
    0x08,
    BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME,
    'L', 'D', 'R', '-', 'R', 'G', 'B',

    // Complete list of 128-bit service UUIDs
    // UUID:
    // 19b10000-e8f2-537e-4f6c-d104768a1214
    0x11,
    BLUETOOTH_DATA_TYPE_COMPLETE_LIST_OF_128_BIT_SERVICE_CLASS_UUIDS,
    0x00, 0x00, 0xb1, 0x19,
    0xf2, 0xe8,
    0x7e, 0x53,
    0x4f, 0x6c,
    0xd1, 0x04,
    0x76, 0x8a,
    0x12, 0x14
};

static const uint8_t adv_data_len = sizeof(adv_data);

// ============================================================
// BLE event registration
// ===========================================================
static btstack_packet_callback_registration_t
    hci_event_callback_registration;

// ============================================================
// PWM state
// ============================================================
static uint red_slice;
static uint green_slice;
static uint blue_slice;

static uint16_t red_channel;
static uint16_t green_channel;
static uint16_t blue_channel;

// ============================================================
// Current color
// ============================================================
static uint8_t current_red = 65;
static uint8_t current_green = 105;
static uint8_t current_blue = 225;


// ============================================================
// LED output and notification state
// ============================================================
static bool led_output_enabled = false;

static bool notification_active = false;
static bool led_phase_on = false;

static uint32_t notification_start_ms = 0;

// Button debounce state.
// The button uses an internal pull-up:
// HIGH = released, LOW = pressed.

static bool button_last_read = true;
static bool button_stable_state = true;

static uint32_t button_last_change_ms = 0;


// ============================================================
// PWM setup
// ============================================================

static void setup_rgb_pwm()
{
    gpio_set_function(RED_LED_GPIO, GPIO_FUNC_PWM);
    gpio_set_function(GREEN_LED_GPIO, GPIO_FUNC_PWM);
    gpio_set_function(BLUE_LED_GPIO, GPIO_FUNC_PWM);

    red_slice = pwm_gpio_to_slice_num(RED_LED_GPIO);
    green_slice = pwm_gpio_to_slice_num(GREEN_LED_GPIO);
    blue_slice = pwm_gpio_to_slice_num(BLUE_LED_GPIO);

    red_channel = pwm_gpio_to_channel(RED_LED_GPIO);
    green_channel = pwm_gpio_to_channel(GREEN_LED_GPIO);
    blue_channel = pwm_gpio_to_channel(BLUE_LED_GPIO);

    // 8-bit PWM range: 0-255
    pwm_config config = pwm_get_default_config();

    pwm_config_set_wrap(&config, 255);

    // Default PWM clock is fast enough for LEDs.
    pwm_config_set_clkdiv(&config, 1.0f);

    pwm_init(red_slice, &config, false);

    if (green_slice != red_slice) {
        pwm_init(green_slice, &config, false);
    }

    if (blue_slice != red_slice &&
        blue_slice != green_slice) {
        pwm_init(blue_slice, &config, false);
    }

    pwm_set_enabled(red_slice, true);

    if (green_slice != red_slice) {
        pwm_set_enabled(green_slice, true);
    }

    if (blue_slice != red_slice &&
        blue_slice != green_slice) {
        pwm_set_enabled(blue_slice, true);
    }
}

static void apply_rgb_output()
{
    if (led_output_enabled) {
        pwm_set_chan_level(
            red_slice, red_channel, current_red
        );

        pwm_set_chan_level(
            green_slice, green_channel, current_green
        );

        pwm_set_chan_level(
            blue_slice, blue_channel, current_blue
        );
    }
    else {
        pwm_set_chan_level(red_slice, red_channel, 0);
        pwm_set_chan_level(green_slice, green_channel, 0);
        pwm_set_chan_level(blue_slice, blue_channel, 0);
    }
}

static void set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    current_red = r;
    current_green = g;
    current_blue = b;

    apply_rgb_output();

    printf(
        "RGB updated: R=%u G=%u B=%u\n",
        r, g, b
    );
}


// ============================================================
// Notification control
// ============================================================

static void start_notification()
{
    // Ignore additional triggers while active.
    if (notification_active) {
        return;
    }

    notification_active = true;
    notification_start_ms = to_ms_since_boot(get_absolute_time());

    led_phase_on = true;
    led_output_enabled = true;

    // Motor control. Motor is not connected yet.
    gpio_put(MOTOR_GPIO, 1);

    // Start with the selected LED color illuminated.
    apply_rgb_output();

    printf("Notification started.\n");
}

static void stop_notification()
{
    notification_active = false;

    // Motor OFF.
    gpio_put(MOTOR_GPIO, 0);

    // LED OFF, but retain the selected color.
    led_output_enabled = false;
    led_phase_on = false;

    apply_rgb_output();

    printf("Notification finished.\n");
}

static void update_notification()
{
    if (!notification_active) {
        return;
    }

    uint32_t now = to_ms_since_boot(get_absolute_time());

    uint32_t elapsed = now - notification_start_ms;

    // End the notification after 3 seconds.
    if (elapsed >= NOTIFICATION_DURATION_MS) {
        stop_notification();
        return;
    }

    // Toggle LED every 500 ms.
    bool new_phase =
        ((elapsed / BLINK_INTERVAL_MS) % 2) == 0;

    if (new_phase != led_phase_on) {
        led_phase_on = new_phase;
        led_output_enabled = new_phase;

        apply_rgb_output();
    }
}


// ============================================================
// Button setup and polling
// ============================================================

static void setup_notification_gpio()
{
    // Motor control output, initially OFF.
    gpio_init(MOTOR_GPIO);
    gpio_set_dir(MOTOR_GPIO, GPIO_OUT);
    gpio_put(MOTOR_GPIO, 0);

    // Physical button input with internal pull-up.
    gpio_init(BUTTON_GPIO);
    gpio_set_dir(BUTTON_GPIO, GPIO_IN);
    gpio_pull_up(BUTTON_GPIO);

    button_last_read = true;
    button_stable_state = true;

    button_last_change_ms =
        to_ms_since_boot(get_absolute_time());
}

static void poll_physical_button()
{
    uint32_t now = to_ms_since_boot(get_absolute_time());

    bool current_read = gpio_get(BUTTON_GPIO);

    if (current_read != button_last_read) {
        button_last_read = current_read;
        button_last_change_ms = now;
    }

    // Accept the reading after it remains stable for 30 ms.
    if ((now - button_last_change_ms) >= BUTTON_DEBOUNCE_MS) {

        if (current_read != button_stable_state) {

            button_stable_state = current_read;

            // Trigger only when the button is pressed.
            if (!button_stable_state) {
                start_notification();
            }
        }
    }
}

// ============================================================
// HEX helper
// ============================================================

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }

    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }

    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }

    return -1;
}

// ============================================================
// Parse "#RRGGBB"
// ============================================================

static bool parse_hex_color(
    const uint8_t *data,
    uint16_t length,
    uint8_t *r,
    uint8_t *g,
    uint8_t *b
)
{
    if (length != 7) {
        return false;
    }

    if (data[0] != '#') {
        return false;
    }

    int r1 = hex_digit(data[1]);
    int r2 = hex_digit(data[2]);

    int g1 = hex_digit(data[3]);
    int g2 = hex_digit(data[4]);

    int b1 = hex_digit(data[5]);
    int b2 = hex_digit(data[6]);

    if (r1 < 0 || r2 < 0 ||
        g1 < 0 || g2 < 0 ||
        b1 < 0 || b2 < 0) {
        return false;
    }

    *r = (uint8_t)((r1 << 4) | r2);
    *g = (uint8_t)((g1 << 4) | g2);
    *b = (uint8_t)((b1 << 4) | b2);

    return true;
}

// ============================================================
// BLE ATT read callback
// ============================================================

static uint16_t att_read_callback(
    hci_con_handle_t connection_handle,
    uint16_t att_handle,
    uint16_t offset,
    uint8_t *buffer,
    uint16_t buffer_size
)
{
    UNUSED(connection_handle);

    if (att_handle ==
        ATT_CHARACTERISTIC_19b10001_e8f2_537e_4f6c_d104768a1214_01_VALUE_HANDLE) {

        char color[8];

        snprintf(
            color,
            sizeof(color),
            "#%02X%02X%02X",
            current_red,
            current_green,
            current_blue
        );

        return att_read_callback_handle_blob(
            (const uint8_t *)color,
            7,
            offset,
            buffer,
            buffer_size
        );
    }

    return 0;
}

// ============================================================
// BLE ATT write callback
// ============================================================

static int att_write_callback(
    hci_con_handle_t connection_handle,
    uint16_t att_handle,
    uint16_t transaction_mode,
    uint16_t offset,
    uint8_t *buffer,
    uint16_t buffer_size
)
{
    UNUSED(connection_handle);
    UNUSED(offset);

    // Ignore prepare-write / transaction phases for now.
    if (transaction_mode != ATT_TRANSACTION_MODE_NONE) {
        return 0;
    }

    if (att_handle ==
        ATT_CHARACTERISTIC_19b10001_e8f2_537e_4f6c_d104768a1214_01_VALUE_HANDLE) {

        uint8_t r;
        uint8_t g;
        uint8_t b;

        if (parse_hex_color(
                buffer,
                buffer_size,
                &r,
                &g,
                &b
            )) {

            printf("Received BLE color: ");

            for (uint16_t i = 0; i < buffer_size; i++) {
                printf("%c", buffer[i]);
            }

            printf("\n");

            set_rgb(r, g, b);

            return 0;
        }

        printf("Invalid color received over BLE.\n");

        return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;
    }


    // Notification trigger characteristic.
    else if (att_handle ==
        ATT_CHARACTERISTIC_19b10002_e8f2_537e_4f6c_d104768a1214_01_VALUE_HANDLE) {

        if (buffer_size != 1 || buffer[0] != 0x01) {
            printf("Invalid notification command.\n");
            return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;
        }

        printf("Received BLE notification trigger.\n");

        start_notification();

        return 0;
    }

    return 0;
}

// ============================================================
// BLE packet handler
// ============================================================

static void packet_handler(
    uint8_t packet_type,
    uint16_t channel,
    uint8_t *packet,
    uint16_t size
)
{
    UNUSED(channel);
    UNUSED(size);

    if (packet_type != HCI_EVENT_PACKET) {
        return;
    }

    uint8_t event_type =
        hci_event_packet_get_type(packet);

    switch (event_type) {

        case BTSTACK_EVENT_STATE:

            if (btstack_event_state_get_state(packet)
                == HCI_STATE_WORKING) {

                printf("Bluetooth initialized.\n");
                printf("Advertising as LDR-RGB.\n");

                gap_advertisements_set_params(
                    0x0030,
                    0x0060,
                    0,
                    0,
                    NULL,
                    0x07,
                    0
                );

                gap_advertisements_set_data(
                    adv_data_len,
                    (uint8_t *)adv_data
                );

                gap_advertisements_enable(1);
            }

            break;

        case HCI_EVENT_LE_META:

            if (hci_event_le_meta_get_subevent_code(packet)
                == HCI_SUBEVENT_LE_CONNECTION_COMPLETE) {

                printf("BLE device connected.\n");
            }

            break;

        case HCI_EVENT_DISCONNECTION_COMPLETE:

            printf("BLE device disconnected.\n");

            // Start advertising again.
            gap_advertisements_enable(1);

            break;

        default:
            break;
    }
}

int main() {
    stdio_init_all();
    sleep_ms(10000);

    printf("\n=============================\n");
    printf("LDR RGB RP2350\n");
    printf("=============================\n");
    fflush(stdout);

    // Initialize PWM for RGB LED control.
    setup_rgb_pwm();
    setup_notification_gpio();

    printf("Checkpoint 1: RGB PWM initialized.\n");
    fflush(stdout);

    // Initial color: Royal Blue (#4169E1).
    set_rgb(
        current_red,
        current_green,
        current_blue
    );

    // Initialize CYW43 Bluetooth hardware.
    if (cyw43_arch_init()) {
        printf("ERROR: CYW43 initialization failed.\n");
        fflush(stdout);
        return 1;
    }

    printf("Checkpoint 2: CYW43 initialized.\n");
    fflush(stdout);

    // Initialize Bluetooth protocol layers.
    l2cap_init();
    sm_init();

    sm_set_io_capabilities(
        IO_CAPABILITY_NO_INPUT_NO_OUTPUT
    );

    sm_set_authentication_requirements(0);

    printf("Checkpoint 3: Bluetooth protocol initialized.\n");
    fflush(stdout);

    // Initialize GATT server.
    att_server_init(
        profile_data,
        att_read_callback,
        att_write_callback
    );

    // Register HCI event handler.
    hci_event_callback_registration.callback =
        &packet_handler;

    hci_add_event_handler(
        &hci_event_callback_registration
    );

    // Register ATT event handler.
    att_server_register_packet_handler(
        packet_handler
    );

    printf("Checkpoint 4: GATT server initialized.\n");
    fflush(stdout);

    // Turn Bluetooth on.
    hci_power_control(HCI_POWER_ON);

    printf("Waiting for BLE connection...\n");
    fflush(stdout);

    while (true) {
        poll_physical_button();
        update_notification();
        sleep_ms(5);
    }

    return 0;
}
