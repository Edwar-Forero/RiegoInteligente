# Regador Inteligente con ESP32-S3

Sistema automatizado de riego con **ESP32-S3-N16R8** desarrollado en **PlatformIO (Arduino)** que mide humedad del suelo, temperatura y humedad ambiental, muestra el estado en una pantalla OLED y controla una minibomba de agua mediante una etapa segura de relé, además de ofrecer una interfaz web local por Wi-Fi.

## Características principales
- **Medición de sustrato y ambiente:** sensor capacitivo de suelo (`GPIO 4`, `ADC1`) calibrado en tierra real (`3250` seco / `1220` mojado) y sensor ambiental `SHT31` por I2C.
- **Visualización local:** pantalla OLED `SSD1306` (`128×64`, `0x3C`) compartiendo bus I2C (`SDA = GPIO 17`, `SCL = GPIO 18`).
- **Control seguro de bomba:** módulo relé `HW-307` aislado con etapa driver NPN (`2N2222A` + resistencia `1 kΩ` en `GPIO 5`), fuente externa `5 V / 2 A` y diodo flyback `RL207`.
- **Modos y protecciones:** arranque seguro en `OFF`, modo `Automático` con histéresis (`30 %` inicio / `55 %` parada), pulso ajustable por tamaño de matera (`1–30 s`, `8 s` por defecto), *cooldown* de `30 s`, modo `Manual` con límite de `20 s` y bloqueo automático si falla el sensor de suelo.
- **Panel web local (sin Internet):** Access Point `RiegoInteligente-AP` (clave `riego1234`) en `http://192.168.4.1` con gráfico animado de la planta.

## Documentación del proyecto
- **Documentación completa en PDF (hardware + software):** [`docs/Documentacion_Riego_Inteligente.pdf`](docs/Documentacion_Riego_Inteligente.pdf)
- **Especificación técnica del proyecto:** [`README_regador_inteligente.md`](README_regador_inteligente.md)
- **Guía de armado paso a paso (protoboard doble):** [`GUIA_ARMADO_Y_CONEXIONES.md`](GUIA_ARMADO_Y_CONEXIONES.md) y [`docs/guia_armado_visual.html`](docs/guia_armado_visual.html)
- **Guía de pruebas aisladas (`test_*`):** [`GUIA_PRUEBAS_Y_AVANCE.md`](GUIA_PRUEBAS_Y_AVANCE.md)

## Cómo compilar y cargar
- **Firmware principal:**
  ```powershell
  pio run -e esp32-s3-devkitm-1 -t upload
  pio device monitor -e esp32-s3-devkitm-1
  ```
- **Entornos de prueba aislados (no interfieren con `src/main.cpp`):**
  `test_board`, `test_i2c_scanner`, `test_oled`, `test_sht31`, `test_soil`, `test_pump`.
  ```powershell
  pio run -e test_pump -t upload
  ```
  *(Conectar el cable USB al puerto **UART derecho** de la placa para ver el Monitor Serie a `115200` baudios).*
