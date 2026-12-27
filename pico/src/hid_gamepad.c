#include "hid_gamepad.h"
#include <string.h>

#define PAGE_DESKTOP 0x01
#define PAGE_BUTTON 0x09
#define MAX_USAGES 32
#define MAX_REPORT_IDS 16
#define MAX_STACK 4

typedef struct {
    uint16_t page;
    int32_t min, max;
    uint32_t max_raw;
    uint8_t max_size;
    uint32_t size, count;
    uint8_t id;
} globals_t;

// Orden de botones de los mandos DirectInput (Logitech, PS4 y la mayoría).
static const uint16_t buttons_dinput[] = {
    BTN_X, BTN_A, BTN_B, BTN_Y, BTN_LB, BTN_RB, 0, 0, BTN_BACK, BTN_START};
// Orden de los mandos en modo Android, que declaran 15 botones o más.
static const uint16_t buttons_android[] = {
    BTN_A, BTN_B, 0, BTN_X, BTN_Y, 0, BTN_LB, BTN_RB, 0, 0, BTN_BACK, BTN_START};

static uint16_t *offset_for(uint8_t id, uint8_t *ids, uint16_t *offsets, int *n) {
    for (int i = 0; i < *n; i++)
        if (ids[i] == id) return &offsets[i];
    if (*n == MAX_REPORT_IDS) return NULL;
    ids[*n] = id;
    offsets[*n] = 0;
    return &offsets[(*n)++];
}

bool hid_map_parse(const uint8_t *desc, size_t len, hid_map_t *map) {
    globals_t g = {0}, stack[MAX_STACK];
    int depth = 0;
    uint32_t usages[MAX_USAGES], usage_min = 0;
    int usage_count = 0;
    uint8_t ids[MAX_REPORT_IDS];
    uint16_t offsets[MAX_REPORT_IDS];
    int id_count = 0;

    memset(map, 0, sizeof(*map));
    for (size_t pos = 0; pos < len;) {
        uint8_t head = desc[pos++];
        if (head == 0xFE) { // elemento largo, no se usa en mandos
            if (pos >= len) break;
            pos += 2u + desc[pos];
            continue;
        }
        uint8_t size = (head & 3) == 3 ? 4 : head & 3;
        if (pos + size > len) break;
        uint32_t u = 0;
        for (int i = 0; i < size; i++) u |= (uint32_t)desc[pos + i] << (8 * i);
        int32_t s = size == 1 ? (int8_t)u : size == 2 ? (int16_t)u : (int32_t)u;
        pos += size;

        switch (head & 0xFC) {
        case 0x04: g.page = (uint16_t)u; break;
        case 0x14: g.min = s; break;
        case 0x24: g.max = s; g.max_raw = u; g.max_size = size; break;
        case 0x74: g.size = u; break;
        case 0x94: g.count = u; break;
        case 0x84: g.id = (uint8_t)u; map->uses_ids = true; break;
        case 0xA4: if (depth < MAX_STACK) stack[depth++] = g; break;
        case 0xB4: if (depth > 0) g = stack[--depth]; break;
        case 0x08: // uso
            if (size < 4) u |= (uint32_t)g.page << 16;
            if (usage_count < MAX_USAGES) usages[usage_count++] = u;
            break;
        case 0x18: // uso mínimo
            usage_min = size < 4 ? u | (uint32_t)g.page << 16 : u;
            break;
        case 0x28: // uso máximo
            if (size < 4) u |= (uint32_t)g.page << 16;
            for (uint32_t v = usage_min; v <= u && usage_count < MAX_USAGES; v++)
                usages[usage_count++] = v;
            break;
        case 0x80: { // entrada
            uint16_t *offset = offset_for(g.id, ids, offsets, &id_count);
            if (!offset || g.size > 32 || g.count > 512) return false;
            // Solo datos variables y absolutos (descarta relleno y ratones).
            bool usable = (u & 0x07) == 0x02 && g.size > 0 && usage_count > 0;
            for (uint32_t i = 0; usable && i < g.count; i++) {
                uint32_t usage = usages[i < (uint32_t)usage_count ? i : (uint32_t)usage_count - 1];
                hid_field_t f = {g.id, (uint8_t)g.size, (uint16_t)(*offset + i * g.size),
                                 g.min, g.max};
                // Muchos mandos escriben 255 en un byte, que con signo sería -1.
                if (f.max < f.min && g.max_size < 4) f.max = (int32_t)g.max_raw;
                uint16_t page = usage >> 16, code = usage & 0xFFFF;
                if (page == PAGE_DESKTOP) {
                    if (code == 0x30 && !map->x.bits) map->x = f;
                    if (code == 0x31 && !map->y.bits) map->y = f;
                    if (code == 0x39 && !map->hat.bits) map->hat = f;
                } else if (page == PAGE_BUTTON && code >= 1 && code <= HID_MAX_BUTTONS &&
                           !map->buttons[code - 1].bits) {
                    map->buttons[code - 1] = f;
                    if (code > map->button_count) map->button_count = (uint8_t)code;
                }
            }
            *offset = (uint16_t)(*offset + g.size * g.count);
            usage_count = 0;
            usage_min = 0;
            break;
        }
        case 0x90: // salida
        case 0xB0: // característica
        case 0xA0: // colección
        case 0xC0: // fin de colección
            usage_count = 0;
            usage_min = 0;
            break;
        }
    }
    return map->x.bits > 1 && map->y.bits > 1 && map->x.max > map->x.min &&
           map->y.max > map->y.min && map->button_count >= 4;
}

static bool extract(const hid_field_t *f, uint8_t id, const uint8_t *data, size_t len, int32_t *out) {
    if (!f->bits || f->report_id != id || (size_t)f->offset + f->bits > len * 8) return false;
    uint32_t v = 0;
    for (int i = 0; i < f->bits; i++) {
        unsigned bit = f->offset + (unsigned)i;
        v |= (uint32_t)(data[bit / 8] >> (bit % 8) & 1) << i;
    }
    if (f->min < 0 && f->bits < 32 && (v >> (f->bits - 1) & 1)) v |= ~0u << f->bits;
    *out = (int32_t)v;
    return true;
}

static int16_t scale(int32_t v, int32_t min, int32_t max) {
    if (v < min) v = min;
    if (v > max) v = max;
    return (int16_t)((((int64_t)v - min) * 2000) / ((int64_t)max - min) - 1000);
}

static bool all_zero(const uint8_t *p, size_t len) {
    while (len--)
        if (*p++) return false;
    return true;
}

bool hid_map_read(const hid_map_t *map, const uint8_t *report, size_t len, gamepad_t *out) {
    uint8_t id = 0;
    if (map->uses_ids) {
        if (len < 1) return false;
        id = *report++;
        len--;
    }
    // Algunos receptores mandan todo en cero al perder la señal. Con ejes de
    // 0 a 255 eso sería "adelante e izquierda a fondo", así que se descarta.
    if (map->y.min == 0 && all_zero(report, len)) return false;

    int32_t x, y, v;
    if (!extract(&map->x, id, report, len, &x) || !extract(&map->y, id, report, len, &y))
        return false;
    memset(out, 0, sizeof(*out));
    out->x = scale(x, map->x.min, map->x.max);
    out->y = (int16_t)-scale(y, map->y.min, map->y.max); // en HID, arriba es el mínimo

    bool android = map->button_count >= 15;
    const uint16_t *table = android ? buttons_android : buttons_dinput;
    size_t n = android ? sizeof(buttons_android) / 2 : sizeof(buttons_dinput) / 2;
    for (size_t i = 0; i < n; i++)
        if (extract(&map->buttons[i], id, report, len, &v) && v) out->buttons |= table[i];

    if (extract(&map->hat, id, report, len, &v)) {
        static const uint16_t dirs[8] = {
            BTN_UP, BTN_UP | BTN_RIGHT, BTN_RIGHT, BTN_RIGHT | BTN_DOWN,
            BTN_DOWN, BTN_DOWN | BTN_LEFT, BTN_LEFT, BTN_LEFT | BTN_UP};
        v -= map->hat.min;
        if (v >= 0 && v < 8) out->buttons |= dirs[v];
    }
    return true;
}

bool ps3_read(const uint8_t *r, size_t len, gamepad_t *out) {
    if (len < 10 || r[0] != 0x01 || all_zero(r + 6, 4)) return false;
    memset(out, 0, sizeof(*out));
    out->x = scale(r[6], 0, 255);
    out->y = (int16_t)-scale(r[7], 0, 255);
    static const uint16_t first[8] = {BTN_BACK, 0, 0, BTN_START, BTN_UP, BTN_RIGHT, BTN_DOWN, BTN_LEFT};
    static const uint16_t second[8] = {0, 0, BTN_LB, BTN_RB, BTN_Y, BTN_B, BTN_A, BTN_X};
    for (int i = 0; i < 8; i++) {
        if (r[2] >> i & 1) out->buttons |= first[i];
        if (r[3] >> i & 1) out->buttons |= second[i];
    }
    return true;
}
