// Lee mandos USB HID genéricos (modo DirectInput / Android / PlayStation) a
// partir de su descriptor, sin depender de la marca.
#pragma once
#include "gamepad.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HID_MAX_BUTTONS 24

typedef struct {
    uint8_t report_id;
    uint8_t bits; // 0 = no existe
    uint16_t offset;
    int32_t min, max;
} hid_field_t;

typedef struct {
    bool uses_ids;
    hid_field_t x, y, hat;
    hid_field_t buttons[HID_MAX_BUTTONS];
    uint8_t button_count;
} hid_map_t;

// Devuelve true si el descriptor es de un mando (palanca X/Y y botones).
bool hid_map_parse(const uint8_t *desc, size_t len, hid_map_t *map);
// Devuelve true si el reporte trae la palanca y actualizó `out`.
bool hid_map_read(const hid_map_t *map, const uint8_t *report, size_t len, gamepad_t *out);
// Mandos de PS3 (y copias), cuyo descriptor no describe bien los controles.
bool ps3_read(const uint8_t *report, size_t len, gamepad_t *out);
