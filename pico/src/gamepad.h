#pragma once
#include <stdint.h>

enum {
    BTN_A = 1 << 0,
    BTN_B = 1 << 1,
    BTN_X = 1 << 2,
    BTN_Y = 1 << 3,
    BTN_LB = 1 << 4,
    BTN_RB = 1 << 5,
    BTN_BACK = 1 << 6,
    BTN_START = 1 << 7,
    BTN_UP = 1 << 8,
    BTN_DOWN = 1 << 9,
    BTN_LEFT = 1 << 10,
    BTN_RIGHT = 1 << 11,
};

// Estado del mando, igual para cualquier tipo de mando.
typedef struct {
    int16_t x; // -1000 izquierda, 1000 derecha
    int16_t y; // -1000 atrás, 1000 adelante
    uint16_t buttons;
} gamepad_t;
