// Lógica de manejo. No usa hardware, así que se prueba en la computadora.
#pragma once
#include "gamepad.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    // Entrada del mando
    bool connected;
    gamepad_t pad;
    uint32_t last_report_ms;
    uint32_t last_change_ms;
    // Estado
    bool armed;
    bool need_neutral; // se perdió la señal: hay que soltar la palanca
    uint8_t level;
    uint16_t prev_buttons;
    uint32_t last_update_ms;
    float speed, steer;
    // Extras
    bool lights, aux1, aux2, horn;
} drive_t;

void drive_init(drive_t *d, uint32_t now);
void drive_set_connected(drive_t *d, bool connected, uint32_t now);
void drive_on_report(drive_t *d, const gamepad_t *pad, uint32_t now);
void drive_update(drive_t *d, uint32_t now, int16_t *speed, int16_t *steer);
