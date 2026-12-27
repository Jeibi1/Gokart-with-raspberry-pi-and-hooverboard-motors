# Gokart con Raspberry Pi Pico W y motores de hoverboard

Un control de videojuegos inalámbrico de 2.4 GHz maneja el carrito:

```
control ))) receptor USB -> Pico W -> placa principal de la hoverboard -> 2 motores
```

- **[docs/GUIA.md](docs/GUIA.md)**: conexiones, cómo cargar los programas y las pruebas antes de rodar.
- **`pico/src/config.h`**: pines, velocidades y sentido de marcha.
- **`pico/`**: programa del Pico W. **`pico/test/`**: pruebas que corren en la computadora.

La placa principal usa el firmware
[hoverboard-firmware-hack-FOC](https://github.com/EFeru/hoverboard-firmware-hack-FOC) sin cambios, en su variante `VARIANT_USART`.

## Controles

| Control | Función |
|---|---|
| START | Activa el carrito (con la palanca suelta) |
| **B** | **Paro**: frena y desactiva hasta volver a presionar START |
| Palanca izquierda | Adelante, atrás y giro. Solo hacia un lado, gira en su lugar |
| Cruceta arriba / abajo | Sube / baja el nivel de velocidad (3 niveles) |
| X | Luces, GP10 (enciende/apaga) |
| Y | Extra 1, GP11 (enciende/apaga) |
| RB | Extra 2, GP13 (enciende/apaga) |
| A | Bocina, GP12 (mientras se presiona) |

## LED del Pico W

| LED | Significado |
|---|---|
| Parpadeo rápido | No reconoce ningún control |
| Parpadeo lento | Control conectado, falta START |
| Fijo | Listo para manejar |
| Fijo con cortes breves | Activado, pero la placa principal no responde |
