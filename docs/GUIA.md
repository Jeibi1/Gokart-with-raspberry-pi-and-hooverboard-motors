# Guía de conexión y puesta en marcha

Haz los pasos en orden y **con las ruedas en el aire** hasta terminar la sección 5.

## 1. Lo que falta conseguir

- **Adaptador OTG micro USB a USB-A**, para enchufar el receptor del control al Pico W.
- **Convertidor reductor (buck) a 5 V** que acepte al menos 20 V de entrada.
- **Interruptor o conector de corte** en el positivo de la batería, al alcance de la mano. El botón B depende de la señal de radio; este no.
- Para los extras: módulos de relé o MOSFET que se activen con 3.3 V.

## 2. Firmware de la placa principal

Comprueba primero que tu placa sea **una sola, con los dos motores conectados a ella**, y que el chip diga **STM32F103RCT6** (o RET6). Si tienes dos placas iguales o el chip termina en C8T6, este firmware no sirve.

> Desbloquear el chip **borra para siempre el firmware original**: la placa ya no volverá a ser una hoverboard.

1. Conecta el ST-LINK V2 a los pads de la placa: **GND, SWDIO y SWCLK. No conectes los 3.3 V del ST-LINK**, porque puede quemar la placa.
2. Conecta la batería. **Mantén presionado el botón de encendido durante todo el desbloqueo y la carga**; si lo sueltas, la placa se apaga a la mitad.
3. Sigue una de estas dos opciones.

### Opción A: STM32 ST-LINK Utility (Windows)

Necesitas `hoverboard_VARIANT_USART.hex`, que está en los archivos del proyecto. Es el firmware de la opción B ya compilado, sin cambios (licencia GPL-3.0, [código fuente](https://github.com/EFeru/hoverboard-firmware-hack-FOC/tree/4f141cbc97b297e194fd58e56444bd0322f902ac)).

1. **Target > Connect**. Mira a la derecha **Device ID**: debe ser **0x414** (High-density). Si es 0x410 (Medium-density), detente: es otro tipo de placa. Conectar no borra nada.
2. Si sale `Can not read memory!`, el chip está bloqueado. En **Target > Option Bytes**, pon **Read Out Protection** en **Disabled** y presiona **Apply**. **Este es el paso que borra el firmware original.** Después vuelve a **Target > Connect**.
3. **File > Open file** y elige `hoverboard_VARIANT_USART.hex`.
4. **Target > Program & Verify**. La dirección debe ser `0x08000000`. Presiona **Start** y espera a que termine la verificación.
5. **Target > Disconnect**, suelta el botón y desconecta el ST-LINK.

### Opción B: OpenOCD y PlatformIO

1. Desbloquea el chip con OpenOCD (solo la primera vez):
   ```
   openocd -f interface/stlink-v2.cfg -f target/stm32f1x.cfg -c init -c "reset halt" -c "stm32f1x unlock 0" -c "reset halt" -c exit
   ```
   Después quita y pon la alimentación de la placa.
2. Con [PlatformIO](https://platformio.org) instalado, descarga y carga el firmware. No hay que editar nada:
   ```
   git clone https://github.com/EFeru/hoverboard-firmware-hack-FOC
   cd hoverboard-firmware-hack-FOC
   git checkout 4f141cbc97b297e194fd58e56444bd0322f902ac
   pio run -e VARIANT_USART -t upload
   ```

### Comprobación

Al encenderla debe sonar una melodía y luego tres pitidos graves que se repiten: significa "no recibo órdenes", y es lo correcto porque el Pico aún no está.

Para encenderla, presiona el botón y suéltalo. Si lo mantienes unos 5 segundos entras a la calibración automática, que no se usa aquí.

Más ayuda: [compilar y cargar](https://github.com/EFeru/hoverboard-firmware-hack-FOC/wiki/Compiling-and-flashing-the-firmware), [desbloquear](https://github.com/EFeru/hoverboard-firmware-hack-FOC/wiki/How-to-Unlock-MCU-Flash).

## 3. Programa del Pico W

1. Desconecta del Pico el receptor y **los 5 V del convertidor**. Nunca tengas los 5 V y la computadora conectados a la vez.
2. Mantén presionado BOOTSEL y conecta el Pico a la computadora. Aparece una memoria USB llamada `RPI-RP2`.
3. Copia ahí `gokart.uf2`. El Pico se reinicia y su LED parpadea rápido.

Para obtener `gokart.uf2` después de cambiar `pico/src/config.h`, sube el cambio a GitHub y descárgalo de la pestaña **Actions** (archivo `gokart-uf2`), o compílalo con [pico-sdk 2.3.1](https://github.com/raspberrypi/pico-sdk):

```
cmake -S pico -B build/pico -DCMAKE_BUILD_TYPE=Release
cmake --build build/pico
```

## 4. Conexiones

Usa el **cable izquierdo de los sensores**: el conector de 4 cables donde iba una de las placas laterales (el cable largo). Las placas laterales ya no se usan.

> **El cable rojo trae 12 a 15 V y destruye el Pico si lo toca.** En algunas placas los colores cambian. Con la placa encendida, mide con multímetro los 4 cables contra el negativo de la batería antes de conectar nada: uno debe dar 0 V (GND), uno 12 a 15 V, y los otros dos no más de 3.3 V.

| Cable de la placa | Va a |
|---|---|
| Rojo (12-15 V) | Entrada + del convertidor |
| Negro (GND) | Entrada − del convertidor |
| Verde (RX) | Pico **GP4** (pin 6) |
| Azul (TX) | Pico **GP5** (pin 7) |

| Convertidor | Va a |
|---|---|
| Salida + (5 V) | Pico **VBUS** (pin 40) |
| Salida − | Pico **GND** (pin 38) |

El receptor del control va en el puerto micro USB del Pico, con el adaptador OTG.

- Ajusta el convertidor a **5.0 V y mídelo antes** de conectar el Pico.
- Los 5 V van en VBUS y no en VSYS, porque VBUS es el que alimenta el receptor USB.
- Así el Pico se enciende y se apaga junto con la placa.
- Esa salida de la placa da unos 200 mA. Alcanza para el Pico y el receptor, pero **no para luces, bocina ni relés**: esos necesitan su propia alimentación. Si sacas un convertidor directo de la batería, debe aceptar **más de 42 V** (la batería cargada llega a 42 V; el LM2596 común solo aguanta 40 V, el LM2596HV sí sirve).
- Los pines GP10 a GP13 solo dan una señal de 3.3 V. Conéctalos a la entrada del relé o MOSFET, nunca a la carga.

## 5. Pruebas con las ruedas en el aire

1. Enciende la placa y el control. El LED del Pico pasa a parpadeo lento. Si sigue rápido, cambia el modo del control (sección 6).
2. Presiona START. El LED queda fijo.
3. Mueve la palanca un poco en cada dirección. Si avanza al revés, cambia `INVERT_SPEED`; si gira al revés, `INVERT_STEER`.
4. Acelera y presiona **B**: las ruedas deben frenar y no volver a moverse hasta START.
5. **Acelera y apaga el control**, o quítale las pilas, sin soltar la palanca. Las ruedas deben parar en un segundo o poco más. **Si siguen girando, no uses el carrito**: pon `FROZEN_TIMEOUT_MS` en 1000, vuelve a cargar el programa y repite.
6. Acelera y desenchufa el receptor. Deben parar.
7. Acelera y desconecta el cable verde (GP4). Deben parar en alrededor de un segundo; la propia placa se encarga.

Solo entonces prueba en el suelo, en un lugar abierto, en el nivel 1 y sin nadie encima.

## 6. Problemas comunes

| Qué pasa | Qué hacer |
|---|---|
| LED en parpadeo rápido con el control encendido | Muchos controles tienen varios modos: mantén HOME o MODE unos segundos hasta que cambien sus luces y prueba cada modo (X-Input o PC es el mejor). El modo Nintendo Switch no está soportado. Revisa que haya 5 V en VBUS |
| El LED queda fijo pero con cortes | La placa no responde: revisa los cables azul y negro, o intercambia azul y verde |
| Tres pitidos graves repetidos | A la placa no le llegan órdenes: revisa el cable verde |
| START o B no hacen lo que deben | En modos que no son X-Input el orden de los botones varía. Cambia a X-Input o ajusta las tablas `buttons_` en `pico/src/hid_gamepad.c` |
| Se detiene solo con la palanca a fondo | El control no manda datos si nada cambia: sube `LINK_TIMEOUT_MS` poco a poco y repite la prueba 5 |
| Pitidos rápidos | Batería baja. La placa se apaga sola cerca de 33.7 V |
| Pita en reversa | Es normal |
| Se apaga tras 8 minutos quieto | Es normal, viene en el firmware de la placa |

Para ver mensajes de diagnóstico, conecta un adaptador USB-serie de 3.3 V a GP0 (pin 1) y GND, a 115200 baudios. Muestra el modelo del control, la palanca, los botones y el voltaje de la batería.
