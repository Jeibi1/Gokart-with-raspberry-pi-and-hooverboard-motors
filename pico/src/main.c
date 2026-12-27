#include "config.h"
#include "drive.h"
#include "hardware/uart.h"
#include "hardware/watchdog.h"
#include "hover_link.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "usb_gamepad.h"
#include <stdio.h>

#define HOVER_UART uart1

static drive_t drive;

static void output_init(uint pin) {
    gpio_init(pin);
    gpio_put(pin, 0);
    gpio_set_dir(pin, GPIO_OUT);
}

// Rápido: sin mando. Lento: falta START. Fijo: listo para manejar.
// Fijo con cortes breves: listo, pero la placa principal no responde.
static bool led_pattern(uint32_t now, bool board_ok) {
    if (!drive.connected) return now / 100 % 2;
    if (!drive.armed) return now / 500 % 2;
    return board_ok || now % 1000 > 150;
}

int main(void) {
    const uint outputs[] = {PIN_LIGHTS, PIN_AUX1, PIN_HORN, PIN_AUX2};
    for (size_t i = 0; i < count_of(outputs); i++) output_init(outputs[i]);

    stdio_init_all();
    uart_init(HOVER_UART, 115200);
    gpio_set_function(PIN_HOVER_TX, GPIO_FUNC_UART);
    gpio_set_function(PIN_HOVER_RX, GPIO_FUNC_UART);
    gpio_pull_up(PIN_HOVER_RX);

    bool led_ok = cyw43_arch_init() == 0; // el LED del Pico W cuelga del chip WiFi
    uint32_t now = to_ms_since_boot(get_absolute_time());
    drive_init(&drive, now);
    usb_gamepad_init(&drive);
    printf("Gokart listo%s\n", watchdog_enable_caused_reboot() ? " (reinicio por watchdog)" : "");
    watchdog_enable(WATCHDOG_MS, true);

    hover_parser_t parser = {0};
    hover_feedback_t feedback = {0};
    uint32_t last_send = now, last_print = now, last_feedback = 0;
    bool got_feedback = false, led = false;

    while (true) {
        watchdog_update();
        usb_gamepad_task();
        now = to_ms_since_boot(get_absolute_time());

        while (uart_is_readable(HOVER_UART)) {
            if (hover_parse(&parser, (uint8_t)uart_getc(HOVER_UART), &feedback)) {
                last_feedback = now;
                got_feedback = true;
            }
        }
        bool board_ok = got_feedback && now - last_feedback < 500;

        if (now - last_send >= SEND_PERIOD_MS) {
            last_send = now;
            int16_t speed, steer;
            uint8_t cmd[HOVER_CMD_LEN];
            drive_update(&drive, now, &speed, &steer);
            hover_encode(steer, speed, cmd);
            uart_write_blocking(HOVER_UART, cmd, sizeof(cmd));

            gpio_put(PIN_LIGHTS, drive.lights);
            gpio_put(PIN_AUX1, drive.aux1);
            gpio_put(PIN_AUX2, drive.aux2);
            gpio_put(PIN_HORN, drive.horn);

            bool on = led_pattern(now, board_ok);
            if (led_ok && on != led) cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
            led = on;

            if (now - last_print >= 1000) {
                last_print = now;
                printf("mando=%d listo=%d nivel=%d x=%d y=%d botones=%03x vel=%d giro=%d "
                       "placa=%d bateria=%d.%02dV rpm=%d/%d\n",
                       drive.connected, drive.armed, drive.level + 1, drive.pad.x, drive.pad.y,
                       drive.pad.buttons, speed, steer, board_ok, feedback.battery / 100,
                       feedback.battery % 100, feedback.speed_l, feedback.speed_r);
            }
        }
    }
}
