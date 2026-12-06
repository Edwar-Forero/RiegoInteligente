# Guía de Avance y Pruebas de Hardware — Riego Inteligente

Este documento resume lo que se ha construido y verificado hasta ahora, cómo está separado el código principal de las pruebas de hardware, y cómo ejecutar de forma independiente la prueba de cada componente.

---

## 1. Arquitectura actual y separación de pruebas

El proyecto está organizado para que **las pruebas individuales nunca interfieran con el firmware principal**:

- **Código principal y módulos reutilizables (`include/` y `src/`):**
  - `include/config.h`: parámetros de configuración, direcciones I2C, calibración y tiempos de seguridad.
  - `include/pins.h`: asignación centralizada de pines GPIO de la `ESP32-S3-N16R8`.
  - `include/types.h`: estructuras y estados compartidos (`SystemMode`, `ErrorFlags`, `SensorReadings`, `PumpStatus`, `SystemState`).
  - `src/bus/i2c_scanner.h/.cpp`: inicialización y escaneo del bus I2C.
  - `src/display/oled_display.h/.cpp`: controlador de la pantalla OLED SSD1306 (`128x64`).
  - `src/sensors/sht31_sensor.h/.cpp`: lectura y validación del sensor ambiental SHT31.
  - `src/sensors/soil_sensor.h/.cpp`: lectura ADC promediada y conversión a porcentaje del sensor capacitivo de suelo.
  - `src/main.cpp`: punto de entrada del **firmware principal** (entorno por defecto `esp32-s3-devkitm-1`).

- **Pruebas aisladas (`src/tests/`):**
  - Contienen programas independientes para probar cada módulo de hardware por separado.
  - En `platformio.ini`, el entorno principal `esp32-s3-devkitm-1` excluye toda la carpeta `src/tests/` (`build_src_filter = +<*> -<tests/>`), mientras que cada entorno `test_*` compila su propio archivo de `src/tests/` en lugar de `src/main.cpp`.

---

## 2. Estado de avance del proyecto

| Etapa | Estado | Qué se hizo / Qué falta |
| :--- | :--- | :--- |
| **Etapa 1: Entorno y placa ESP32-S3** | Completada | Configurado `platformio.ini` (`esp32-s3-devkitm-1`, `921600`, `115200`). Probado en `COM5`: `ESP32-S3 (rev 2)`, `240 MHz`, `16 MB Flash`, `358,292 bytes` heap libre. |
| **Etapa 2: Bus I2C, OLED y SHT31** | Completada | Pines `SDA=17`, `SCL=18` confirmados en placa. OLED detectada en `0x3C` y probada visualmente con éxito. SHT31 probado con éxito *(falta fijar su dirección `0x44` o `0x45` en `include/config.h`)*. |
| **Etapa 3: Sensor capacitivo de suelo** | Lista para probar | Pin `GPIO 4` (`ADC1`) asignado y módulo `soil_sensor` creado. Falta conectar el sensor, medir `RAW` seco/húmedo y calibrar `SOIL_DRY_RAW` / `SOIL_WET_RAW` en `include/config.h`. |
| **Etapa 4: Integración pantalla + sensores** | Pendiente | Mostrar lecturas reales y errores en la OLED simultáneamente. *(Si siguen sin protoboard, se puede usar `Wire` + `Wire1` en pines distintos).* |
| **Etapa 5: Relé y minibomba** | Pendiente | Verificar polaridad (`RELAY_ACTIVE_LEVEL`), compatibilidad 3.3 V del módulo `JQC3F-05VDC-C` y probar bomba con fuente externa DC 3–6 V. |
| **Etapa 6: Lógica automática** | Pendiente | Histéresis, tiempo máximo continuo, cooldown y bloqueo ante fallas de sensores. |
| **Etapa 7: Interfaz web local** | Pendiente | Servidor HTTP local en ESP32-S3 (modo AP/STA) para monitoreo y control. |
| **Etapa 8: Pruebas en sustrato real** | Pendiente | Ajuste final de umbrales y validaciones de seguridad. |

---

## 3. Mapa de pines verificados (`ESP32-S3-N16R8`)

| Componente | Pin del módulo | Pin ESP32-S3 (lado izquierdo) | Notas |
| :--- | :--- | :--- | :--- |
| **OLED SSD1306** (`0x3C`) | `VDD`, `GND`, `SDA`, `SCK` | `3V3`, `GND`, `17`, `18` | `SCK` equivale a `SCL`. |
| **Sensor SHT31** | `VCC`, `GND`, `SDA`, `SCL` | `3V3`, `GND`, `17`, `18` | Comparte bus con OLED si hay protoboard. |
| **Sensor suelo HW-390** | `VCC`, `GND`, `AOUT` | `3V3`, `GND`, `4` | Usa `ADC1` (compatible con Wi-Fi). |
| **Módulo Relé** *(Etapa 5)* | Pendiente | Candidato: `5` | **No conectar** hasta validar polaridad y lógica 3.3 V. |

> **Regla de seguridad:** desconecta siempre el cable USB antes de conectar o cambiar cables en la placa.

---

## 4. Cómo ejecutar cada prueba por separado

### Opción A: Desde VS Code (PlatformIO IDE)
1. En la barra azul inferior de VS Code, haz clic en el selector de entorno (por defecto dice `env:esp32-s3-devkitm-1`).
2. Elige el entorno de prueba que quieras usar (por ejemplo `env:test_soil`).
3. Haz clic en **Upload** (`→`) y luego abre el **Serial Monitor** (ícono de enchufe).
4. Cuando termines de probar, vuelve a seleccionar `env:esp32-s3-devkitm-1` para trabajar en el firmware principal.

### Opción B: Desde la terminal de PlatformIO
- Compilar y subir una prueba:
  ```powershell
  pio run -e <nombre_entorno> -t upload
  ```
- Abrir el monitor serie:
  ```powershell
  pio device monitor
  ```

---

### Detalle de cada prueba disponible

#### 1. `test_board` (`src/tests/test_board.cpp`) — Diagnóstico ESP32-S3
- **Conexiones:** solo cable USB (sin sensores).
- **Qué verifica:** modelo de chip, frecuencia, Flash, PSRAM, memoria libre y *heartbeat* por Serial cada 2 s.

#### 2. `test_i2c_scanner` (`src/tests/test_i2c_scanner.cpp`) — Escáner I2C
- **Conexiones:** OLED o SHT31 (o ambos en paralelo) a `3V3`, `GND`, `SDA=17`, `SCL=18`.
- **Qué verifica:** detecta e imprime cada 5 s las direcciones I2C activas (`0x3C` para OLED, `0x44` o `0x45` para SHT31).

#### 3. `test_oled` (`src/tests/test_oled.cpp`) — Pantalla OLED SSD1306
- **Conexiones:** `VDD -> 3V3`, `GND -> GND`, `SDA -> 17`, `SCK -> 18`.
- **Qué verifica:** inicializa la pantalla en `0x3C`, dibuja el marco de prueba y actualiza el contador de segundos sin bloquear el `loop()`.

#### 4. `test_sht31` (`src/tests/test_sht31.cpp`) — Sensor ambiental SHT31
- **Conexiones:** `VCC -> 3V3`, `GND -> GND`, `SDA -> 17`, `SCL -> 18`.
- **Qué verifica:** detecta la dirección del SHT31 (`0x44` o `0x45`) e imprime temperatura (`°C`) y humedad relativa (`%`) cada segundo.

#### 5. `test_soil` (`src/tests/test_soil.cpp`) — Sensor capacitivo de suelo
- **Conexiones:** `VCC -> 3V3`, `GND -> GND`, `AOUT -> 4` (`GPIO 4`, justo debajo de `RST`).
- **Qué verifica:** imprime cada segundo el valor `RAW` promediado (12 bits, `0..4095`) y, una vez calibrado, el porcentaje estimado (`0..100 %`).
- **Procedimiento para calibrar:**
  1. Sube `test_soil` y abre el Serial Monitor.
  2. Anota el valor `RAW` estable con la sonda en **sustrato seco** (`SOIL_DRY_RAW`).
  3. Introduce únicamente la zona inferior de medición en **sustrato húmedo** (sin mojar los componentes electrónicos superiores) y anota el valor `RAW` (`SOIL_WET_RAW`).
  4. Registra ambos valores en `include/config.h` junto con la dirección del SHT31.
