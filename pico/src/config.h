// Todo lo que normalmente se ajusta está en este archivo.
#pragma once

// ---------- Pines del Pico W ----------
#define PIN_HOVER_TX 4 // GP4 -> RX de la placa principal (cable verde)
#define PIN_HOVER_RX 5 // GP5 <- TX de la placa principal (cable azul)
#define PIN_LIGHTS 10  // botón X: enciende/apaga
#define PIN_AUX1 11    // botón Y: enciende/apaga
#define PIN_HORN 12    // botón A: activo mientras se mantiene presionado
#define PIN_AUX2 13    // botón RB: enciende/apaga

// ---------- Sentido de marcha ----------
// Cambia a 1 si el carrito avanza o gira al revés.
#define INVERT_SPEED 0
#define INVERT_STEER 0

// ---------- Velocidad ----------
// Escala de la placa: 1000 = máximo. Se cambia de nivel con la cruceta
// arriba/abajo y siempre se arranca en el primero.
#define SPEED_LEVELS {200, 400, 650}
// La placa suma/resta la mitad de este valor a cada rueda.
#define STEER_LEVELS {300, 400, 450}
#define DEADZONE 120 // zona muerta de la palanca, de 1000

// ---------- Suavizado (unidades por segundo) ----------
#define ACCEL_RATE 500
#define BRAKE_RATE 1200
#define STOP_RATE 3000 // paro de emergencia o pérdida de señal
#define STEER_RATE 2000

// ---------- Seguridad ----------
// Si el carrito se está moviendo y el mando no manda datos en este tiempo, se
// detiene. Algunos mandos solo mandan datos cuando algo cambia: si el carrito
// se para solo con la palanca a fondo, sube este valor poco a poco.
#define LINK_TIMEOUT_MS 500
// Algunos receptores siguen repitiendo el último dato al perder la señal. Si la
// prueba de apagar el mando (docs/GUIA.md) falla, pon aquí 1000. 0 = apagado.
#define FROZEN_TIMEOUT_MS 0
#define SEND_PERIOD_MS 20
#define WATCHDOG_MS 1000
