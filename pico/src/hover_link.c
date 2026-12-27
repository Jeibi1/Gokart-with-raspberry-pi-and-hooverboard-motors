#include "hover_link.h"
#include <string.h>

#define START_FRAME 0xABCD

static void put16(uint8_t *p, uint16_t v) {
    p[0] = v & 0xFF;
    p[1] = v >> 8;
}

static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

void hover_encode(int16_t steer, int16_t speed, uint8_t out[HOVER_CMD_LEN]) {
    put16(out, START_FRAME);
    put16(out + 2, (uint16_t)steer);
    put16(out + 4, (uint16_t)speed);
    put16(out + 6, (uint16_t)(START_FRAME ^ (uint16_t)steer ^ (uint16_t)speed));
}

bool hover_parse(hover_parser_t *p, uint8_t byte, hover_feedback_t *out) {
    p->buf[p->len++] = byte;
    if (p->len < 2) return false;
    if (p->len == 2) {
        if (get16(p->buf) != START_FRAME) {
            p->buf[0] = p->buf[1];
            p->len = 1;
        }
        return false;
    }
    if (p->len < HOVER_FEEDBACK_LEN) return false;

    uint16_t sum = 0;
    for (int i = 0; i < HOVER_FEEDBACK_LEN; i += 2) sum ^= get16(p->buf + i);
    if (sum != 0) {
        // Desincronizado: busca otro inicio dentro de lo ya recibido.
        size_t i = 1;
        while (i + 1 < HOVER_FEEDBACK_LEN && get16(p->buf + i) != START_FRAME) i++;
        p->len = HOVER_FEEDBACK_LEN - i;
        memmove(p->buf, p->buf + i, p->len);
        return false;
    }
    // inicio, cmd1, cmd2, rpm derecha, rpm izquierda, batería, temperatura, leds, suma
    out->speed_r = (int16_t)get16(p->buf + 6);
    out->speed_l = (int16_t)get16(p->buf + 8);
    out->battery = (int16_t)get16(p->buf + 10);
    out->temperature = (int16_t)get16(p->buf + 12);
    p->len = 0;
    return true;
}
