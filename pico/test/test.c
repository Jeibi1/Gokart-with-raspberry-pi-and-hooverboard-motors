#include "config.h"
#include "drive.h"
#include "hid_gamepad.h"
#include "hover_link.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) \
    do { \
        if (!(c)) { \
            printf("FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); \
            exit(1); \
        } \
    } while (0)

static const int16_t levels[] = SPEED_LEVELS;
static drive_t d;
static uint32_t now;
static int16_t speed, steer;

static void report(int16_t x, int16_t y, uint16_t buttons) {
    gamepad_t p = {x, y, buttons};
    drive_on_report(&d, &p, now);
}

// Simula `ms` milisegundos; si `reporting`, el mando sigue mandando lo mismo.
static void run(uint32_t ms, bool reporting) {
    gamepad_t p = d.pad;
    for (uint32_t end = now + ms; now < end;) {
        now += SEND_PERIOD_MS;
        if (reporting) drive_on_report(&d, &p, now);
        drive_update(&d, now, &speed, &steer);
    }
}

static void start(void) {
    now = 1000;
    drive_init(&d, now);
    drive_set_connected(&d, true, now);
    report(0, 0, BTN_START);
    report(0, 0, 0);
    CHECK(d.armed);
}

static void test_drive(void) {
    // Sin START no se mueve.
    now = 1000;
    drive_init(&d, now);
    drive_set_connected(&d, true, now);
    report(0, 1000, 0);
    run(2000, true);
    CHECK(speed == 0 && steer == 0);
    // START no arma con la palanca movida.
    report(0, 1000, BTN_START);
    CHECK(!d.armed);

    // Todas las direcciones.
    start();
    report(0, 1000, 0);
    run(100, true);
    CHECK(speed > 0 && speed <= 60); // arranque suave
    run(2000, true);
    CHECK(speed == levels[0] && steer == 0);
    report(0, -1000, 0);
    run(3000, true);
    CHECK(speed == -levels[0]);
    report(1000, 0, 0);
    run(2000, true);
    CHECK(speed == 0 && steer > 0);
    report(-1000, 1000, 0);
    run(2000, true);
    CHECK(speed > 0 && steer < 0);
    report(DEADZONE - 1, 1 - DEADZONE, 0);
    run(2000, true);
    CHECK(speed == 0 && steer == 0);

    // Niveles de velocidad, con límite.
    for (int i = 0; i < 5; i++) {
        report(0, 0, BTN_UP);
        report(0, 0, 0);
    }
    report(0, 1000, 0);
    run(3000, true);
    CHECK(speed == levels[2]);

    // B para y hace falta START otra vez.
    report(0, 1000, BTN_B);
    run(400, true);
    CHECK(speed == 0 && !d.armed);
    report(0, 1000, 0);
    run(1000, true);
    CHECK(speed == 0);

    // El mando deja de mandar datos en movimiento.
    start();
    report(0, 1000, 0);
    run(1000, true);
    CHECK(speed == levels[0]);
    run(LINK_TIMEOUT_MS + 200, false);
    CHECK(speed == 0);
    run(1000, true); // vuelve con la palanca aún a fondo
    CHECK(speed == 0);
    report(0, 0, 0);
    report(0, 1000, 0);
    run(1000, true);
    CHECK(speed == levels[0]);

    // En reposo, el silencio no exige nada.
    report(0, 0, 0);
    run(5000, false);
    report(0, 1000, 0);
    run(1000, true);
    CHECK(speed == levels[0]);

    // Se desconecta el receptor.
    d.lights = d.aux1 = d.horn = true;
    drive_set_connected(&d, false, now);
    run(200, false);
    CHECK(speed == 0 && !d.armed && d.lights && !d.aux1 && !d.horn);
    drive_set_connected(&d, true, now);
    report(0, 1000, 0);
    run(1000, true);
    CHECK(speed == 0);

    // Extras.
    start();
    report(0, 0, BTN_X | BTN_A);
    run(200, true);
    CHECK(d.lights && d.horn);
    report(0, 0, 0);
    CHECK(d.lights && !d.horn);
    report(0, 0, BTN_X);
    CHECK(!d.lights);

    // Recorre el desborde del contador de milisegundos.
    now = 0xFFFFFF00u;
    drive_init(&d, now);
    drive_set_connected(&d, true, now);
    report(0, 0, BTN_START);
    report(0, 1000, 0);
    for (int i = 0; i < 100; i++) {
        now += SEND_PERIOD_MS;
        report(0, 1000, 0);
        drive_update(&d, now, &speed, &steer);
    }
    CHECK(speed == levels[0]);
}

static void test_link(void) {
    uint8_t c[HOVER_CMD_LEN];
    hover_encode(-100, 300, c);
    const uint8_t want[] = {0xCD, 0xAB, 0x9C, 0xFF, 0x2C, 0x01, 0x7D, 0x55};
    CHECK(memcmp(c, want, sizeof(c)) == 0);

    uint16_t w[9] = {0xABCD, 1, 2, (uint16_t)-50, 60, 3950, 251, 0, 0};
    for (int i = 0; i < 8; i++) w[8] ^= w[i];
    uint8_t good[18];
    for (int i = 0; i < 9; i++) {
        good[2 * i] = w[i] & 0xFF;
        good[2 * i + 1] = w[i] >> 8;
    }
    hover_parser_t p = {0};
    hover_feedback_t f = {0};
    int n = 0;
    for (int i = 5; i < 18; i++) n += hover_parse(&p, good[i], &f); // empieza a la mitad
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 18; i++) n += hover_parse(&p, good[i], &f);
    CHECK(n == 2 && f.speed_r == -50 && f.speed_l == 60 && f.battery == 3950 && f.temperature == 251);
    // Mensaje cortado seguido de uno bueno.
    n = 0;
    for (int i = 0; i < 9; i++) n += hover_parse(&p, good[i], &f);
    for (int i = 0; i < 18; i++) n += hover_parse(&p, good[i], &f);
    CHECK(n == 1);
    uint8_t bad[18];
    memcpy(bad, good, 18);
    bad[7] ^= 1;
    n = 0;
    for (int i = 0; i < 18; i++) n += hover_parse(&p, bad[i], &f);
    CHECK(n == 0);
}

// Mando DirectInput típico: 4 ejes de 8 bits, cruceta y 12 botones.
static const uint8_t dinput[] = {
    0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x15, 0x00, 0x25, 0xFF, 0x75, 0x08, 0x95, 0x04,
    0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x35, 0x81, 0x02,
    0x25, 0x07, 0x75, 0x04, 0x95, 0x01, 0x09, 0x39, 0x81, 0x42,
    0x25, 0x01, 0x75, 0x01, 0x95, 0x0C, 0x05, 0x09, 0x19, 0x01, 0x29, 0x0C, 0x81, 0x02,
    0xC0};
// Mando con ID de reporte 3, ejes de 16 bits con signo y 16 botones (Android).
static const uint8_t android[] = {
    0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0x85, 0x03,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x10, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x10, 0x81, 0x02,
    0x05, 0x01, 0x16, 0x00, 0x80, 0x26, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x02,
    0x09, 0x30, 0x09, 0x31, 0x81, 0x02, 0xC0};
static const uint8_t mouse[] = {
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01,
    0x95, 0x05, 0x75, 0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x03, 0x81, 0x01, 0x05, 0x01, 0x09, 0x30,
    0x09, 0x31, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x02, 0x81, 0x06, 0xC0};

static void test_hid(void) {
    hid_map_t m;
    gamepad_t g;
    CHECK(hid_map_parse(dinput, sizeof(dinput), &m) && m.button_count == 12);
    const uint8_t rest[] = {0x80, 0x80, 0x80, 0x80, 0x0F, 0x00};
    CHECK(hid_map_read(&m, rest, sizeof(rest), &g));
    CHECK(abs(g.x) < 10 && abs(g.y) < 10 && g.buttons == 0);
    // Arriba a la derecha, cruceta abajo (4), botón 3 (B) y botón 10 (START).
    const uint8_t moved[] = {0xFF, 0x00, 0x80, 0x80, 0x44, 0x20};
    CHECK(hid_map_read(&m, moved, sizeof(moved), &g));
    CHECK(g.x == 1000 && g.y == 1000 && g.buttons == (BTN_B | BTN_START | BTN_DOWN));
    const uint8_t zero[6] = {0};
    CHECK(!hid_map_read(&m, zero, sizeof(zero), &g));
    CHECK(!hid_map_read(&m, rest, 1, &g));

    CHECK(hid_map_parse(android, sizeof(android), &m) && m.uses_ids && m.button_count == 16);
    const uint8_t a[] = {3, 0x02, 0x08, 0x00, 0x80, 0xFF, 0x7F}; // B, START, izquierda, atrás
    CHECK(hid_map_read(&m, a, sizeof(a), &g));
    CHECK(g.x == -1000 && g.y == -1000 && g.buttons == (BTN_B | BTN_START));
    const uint8_t rest16[] = {3, 0, 0, 0, 0, 0, 0}; // aquí todo en cero sí es reposo
    CHECK(hid_map_read(&m, rest16, sizeof(rest16), &g) && g.x == 0 && g.y == 0);
    const uint8_t other[] = {4, 1, 1, 1, 1, 1, 1};
    CHECK(!hid_map_read(&m, other, sizeof(other), &g));

    CHECK(!hid_map_parse(mouse, sizeof(mouse), &m));

    uint8_t ps3[49] = {0x01, 0, 0x08, 0x20, 0, 0, 0x80, 0x00, 0x80, 0x80};
    CHECK(ps3_read(ps3, sizeof(ps3), &g) && g.y == 1000 && g.buttons == (BTN_START | BTN_B));
    ps3[7] = ps3[6] = ps3[8] = ps3[9] = 0;
    CHECK(!ps3_read(ps3, sizeof(ps3), &g));

    // Descriptores y reportes al azar no deben leer fuera de sus límites.
    srand(1);
    for (int i = 0; i < 200000; i++) {
        uint8_t desc[sizeof(dinput)], rep[16];
        memcpy(desc, dinput, sizeof(desc));
        for (int k = 0; k < 4; k++) desc[rand() % sizeof(desc)] = (uint8_t)rand();
        for (size_t k = 0; k < sizeof(rep); k++) rep[k] = (uint8_t)rand();
        size_t len = (size_t)rand() % (sizeof(desc) + 1), rlen = (size_t)rand() % 17;
        uint8_t *exact = malloc(len + 1), *exact_rep = malloc(rlen + 1);
        memcpy(exact + 1, desc, len);
        memcpy(exact_rep + 1, rep, rlen);
        if (hid_map_parse(exact + 1, len, &m) && hid_map_read(&m, exact_rep + 1, rlen, &g))
            CHECK(abs(g.x) <= 1000 && abs(g.y) <= 1000);
        free(exact);
        free(exact_rep);
    }
}

int main(void) {
    test_drive();
    test_link();
    test_hid();
    printf("Todas las pruebas pasaron\n");
    return 0;
}
