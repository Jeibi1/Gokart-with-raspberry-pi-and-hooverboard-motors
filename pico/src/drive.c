#include "drive.h"
#include "config.h"
#include <string.h>

static const int16_t speed_levels[] = SPEED_LEVELS;
static const int16_t steer_levels[] = STEER_LEVELS;
#define LEVELS (sizeof(speed_levels) / sizeof(speed_levels[0]))
_Static_assert(sizeof(speed_levels) == sizeof(steer_levels),
               "SPEED_LEVELS y STEER_LEVELS deben tener la misma cantidad");

void drive_init(drive_t *d, uint32_t now) {
    memset(d, 0, sizeof(*d));
    d->last_update_ms = now;
}

void drive_set_connected(drive_t *d, bool connected, uint32_t now) {
    d->connected = connected;
    d->armed = false;
    d->need_neutral = false;
    d->prev_buttons = 0;
    memset(&d->pad, 0, sizeof(d->pad));
    d->last_report_ms = d->last_change_ms = now;
    d->horn = d->aux1 = d->aux2 = false;
}

static bool is_neutral(const gamepad_t *p) {
    return p->x > -DEADZONE && p->x < DEADZONE && p->y > -DEADZONE && p->y < DEADZONE;
}

// Los botones se procesan con cada reporte para no perder toques cortos.
void drive_on_report(drive_t *d, const gamepad_t *pad, uint32_t now) {
    if (!d->connected) return;
    if (memcmp(pad, &d->pad, sizeof(*pad)) != 0) d->last_change_ms = now;
    d->last_report_ms = now;
    d->pad = *pad;

    uint16_t pressed = pad->buttons & ~d->prev_buttons;
    d->prev_buttons = pad->buttons;

    if (d->need_neutral && is_neutral(pad)) d->need_neutral = false;

    if (pad->buttons & BTN_B) {
        d->armed = false;
    } else if ((pressed & BTN_START) && is_neutral(pad)) {
        d->armed = true;
    }
    if ((pressed & BTN_UP) && d->level + 1u < LEVELS) d->level++;
    if ((pressed & BTN_DOWN) && d->level > 0) d->level--;
    if (pressed & BTN_X) d->lights = !d->lights;
    if (pressed & BTN_Y) d->aux1 = !d->aux1;
    if (pressed & BTN_RB) d->aux2 = !d->aux2;
    d->horn = pad->buttons & BTN_A;
}

// Quita la zona muerta sin que haya un salto al salir de ella.
static float shape(int16_t v, int16_t max) {
    if (v > 1000) v = 1000;
    if (v < -1000) v = -1000;
    if (v > -DEADZONE && v < DEADZONE) return 0;
    float out = v > 0 ? v - DEADZONE : v + DEADZONE;
    return out * max / (1000 - DEADZONE);
}

static float toward(float current, float target, float step) {
    if (current < target) return current + step > target ? target : current + step;
    return current - step < target ? target : current - step;
}

void drive_update(drive_t *d, uint32_t now, int16_t *speed, int16_t *steer) {
    float dt = (now - d->last_update_ms) / 1000.0f;
    d->last_update_ms = now;
    if (dt > 0.1f) dt = 0.1f;

    if (!is_neutral(&d->pad)) {
        bool silent = now - d->last_report_ms > LINK_TIMEOUT_MS;
        bool frozen = FROZEN_TIMEOUT_MS && now - d->last_change_ms > FROZEN_TIMEOUT_MS;
        if (silent || frozen) d->need_neutral = true;
    }

    bool active = d->connected && d->armed && !d->need_neutral;
    float target_speed = active ? shape(d->pad.y, speed_levels[d->level]) : 0;
    float target_steer = active ? shape(d->pad.x, steer_levels[d->level]) : 0;

    float rate, steer_rate = STEER_RATE;
    if (!active) {
        rate = steer_rate = STOP_RATE;
    } else if (d->speed * target_speed < 0) {
        // Al cambiar de sentido, primero frena hasta cero.
        target_speed = 0;
        rate = BRAKE_RATE;
    } else {
        float a = d->speed < 0 ? -d->speed : d->speed;
        float b = target_speed < 0 ? -target_speed : target_speed;
        rate = b < a ? BRAKE_RATE : ACCEL_RATE;
    }
    d->speed = toward(d->speed, target_speed, rate * dt);
    d->steer = toward(d->steer, target_steer, steer_rate * dt);

    *speed = (int16_t)(INVERT_SPEED ? -d->speed : d->speed);
    *steer = (int16_t)(INVERT_STEER ? -d->steer : d->steer);
}
