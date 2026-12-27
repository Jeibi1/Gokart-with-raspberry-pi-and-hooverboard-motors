// Protocolo serie de EFeru/hoverboard-firmware-hack-FOC (VARIANT_USART).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HOVER_CMD_LEN 8
#define HOVER_FEEDBACK_LEN 18

typedef struct {
    int16_t speed_r, speed_l; // rpm
    int16_t battery;          // voltios x 100
    int16_t temperature;      // grados C x 10
} hover_feedback_t;

typedef struct {
    uint8_t buf[HOVER_FEEDBACK_LEN];
    size_t len;
} hover_parser_t;

void hover_encode(int16_t steer, int16_t speed, uint8_t out[HOVER_CMD_LEN]);
// Devuelve true cuando el byte completa un mensaje válido.
bool hover_parse(hover_parser_t *p, uint8_t byte, hover_feedback_t *out);
