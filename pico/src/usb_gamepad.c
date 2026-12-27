// Conecta los mandos USB (XInput y HID) con la lógica de manejo.
#include "usb_gamepad.h"
#include "hid_gamepad.h"
#include "pico/stdlib.h"
#include "tusb.h"
#include "xinput_host.h"
#include <stdio.h>

typedef enum { SRC_NONE, SRC_XINPUT, SRC_HID, SRC_PS3 } source_t;

static drive_t *drive;
static source_t source;
static uint8_t src_dev, src_idx; // solo se obedece a un mando a la vez
static hid_map_t hid_map;
static bool ps3_pending;

static uint32_t now_ms(void) { return to_ms_since_boot(get_absolute_time()); }

static bool is_source(source_t type, uint8_t dev, uint8_t idx) {
    return source == type && src_dev == dev && src_idx == idx;
}

static void attach(source_t type, uint8_t dev, uint8_t idx, const char *name) {
    uint16_t vid = 0, pid = 0;
    tuh_vid_pid_get(dev, &vid, &pid);
    printf("Mando conectado: %s (%04x:%04x)\n", name, vid, pid);
    source = type;
    src_dev = dev;
    src_idx = idx;
    drive_set_connected(drive, true, now_ms());
}

static void detach(void) {
    printf("Mando desconectado\n");
    source = SRC_NONE;
    ps3_pending = false;
    drive_set_connected(drive, false, now_ms());
}

void usb_gamepad_init(drive_t *d) {
    drive = d;
    tuh_init(0);
}

void usb_gamepad_task(void) {
    tuh_task();
    if (ps3_pending) {
        // Los mandos de PS3 no mandan datos hasta recibir esta orden.
        static uint8_t enable[] = {0x42, 0x0C, 0x00, 0x00};
        if (tuh_hid_set_report(src_dev, src_idx, 0xF4, HID_REPORT_TYPE_FEATURE, enable, sizeof(enable)))
            ps3_pending = false;
    }
}

// ---------- XInput ----------

usbh_class_driver_t const *usbh_app_driver_get_cb(uint8_t *count) {
    *count = 1;
    return &usbh_xinput_driver;
}

void tuh_xinput_mount_cb(uint8_t dev, uint8_t idx, const xinputh_interface_t *itf) {
    (void)itf;
    if (source == SRC_NONE) attach(SRC_XINPUT, dev, idx, "XInput");
    tuh_xinput_set_led(dev, idx, 1, false);
    tuh_xinput_receive_report(dev, idx);
}

void tuh_xinput_umount_cb(uint8_t dev, uint8_t idx) {
    if (is_source(SRC_XINPUT, dev, idx)) detach();
}

void tuh_xinput_report_received_cb(uint8_t dev, uint8_t idx, xinputh_interface_t const *itf, uint16_t len) {
    (void)len;
    if (is_source(SRC_XINPUT, dev, idx) && itf->last_xfer_result == XFER_RESULT_SUCCESS &&
        itf->connected && itf->new_pad_data) {
        static const struct { uint16_t from, to; } map[] = {
            {XINPUT_GAMEPAD_A, BTN_A}, {XINPUT_GAMEPAD_B, BTN_B},
            {XINPUT_GAMEPAD_X, BTN_X}, {XINPUT_GAMEPAD_Y, BTN_Y},
            {XINPUT_GAMEPAD_LEFT_SHOULDER, BTN_LB}, {XINPUT_GAMEPAD_RIGHT_SHOULDER, BTN_RB},
            {XINPUT_GAMEPAD_BACK, BTN_BACK}, {XINPUT_GAMEPAD_START, BTN_START},
            {XINPUT_GAMEPAD_DPAD_UP, BTN_UP}, {XINPUT_GAMEPAD_DPAD_DOWN, BTN_DOWN},
            {XINPUT_GAMEPAD_DPAD_LEFT, BTN_LEFT}, {XINPUT_GAMEPAD_DPAD_RIGHT, BTN_RIGHT}};
        gamepad_t pad = {
            .x = (int16_t)(itf->pad.sThumbLX * 1000 / 32767),
            .y = (int16_t)(itf->pad.sThumbLY * 1000 / 32767),
        };
        for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++)
            if (itf->pad.wButtons & map[i].from) pad.buttons |= map[i].to;
        drive_on_report(drive, &pad, now_ms());
    }
    tuh_xinput_receive_report(dev, idx);
}

// ---------- HID ----------

void tuh_hid_mount_cb(uint8_t dev, uint8_t idx, uint8_t const *desc, uint16_t len) {
    uint16_t vid = 0, pid = 0;
    tuh_vid_pid_get(dev, &vid, &pid);
    if (source == SRC_NONE) {
        if (vid == 0x054C && pid == 0x0268) {
            attach(SRC_PS3, dev, idx, "PS3");
            ps3_pending = true;
        } else if (hid_map_parse(desc, len, &hid_map)) {
            attach(SRC_HID, dev, idx, "HID");
        } else {
            printf("HID ignorado (%04x:%04x), no parece un mando\n", vid, pid);
        }
    }
    tuh_hid_receive_report(dev, idx);
}

void tuh_hid_umount_cb(uint8_t dev, uint8_t idx) {
    if (is_source(SRC_HID, dev, idx) || is_source(SRC_PS3, dev, idx)) detach();
}

void tuh_hid_report_received_cb(uint8_t dev, uint8_t idx, uint8_t const *report, uint16_t len) {
    gamepad_t pad;
    if ((is_source(SRC_HID, dev, idx) && hid_map_read(&hid_map, report, len, &pad)) ||
        (is_source(SRC_PS3, dev, idx) && ps3_read(report, len, &pad)))
        drive_on_report(drive, &pad, now_ms());
    tuh_hid_receive_report(dev, idx);
}
