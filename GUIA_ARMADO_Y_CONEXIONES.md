# Guía Paso a Paso de Armado y Conexiones — Regador Inteligente

Esta guía explica **exactamente dónde va conectado cada cable**, cómo distribuir la **protoboard** sin mezclar voltajes (`3.3 V` vs `5 V`), cómo armar el circuito de la **bomba + relé + diodo**, y cómo montar el **armazón físico** separando la electrónica del agua.

---

## 1. Diagrama completo de cableado

![Diagrama completo de cableado](docs/diagrama_cableado.svg)

### Resumen rápido de arquitectura eléctrica (Mermaid)

```mermaid
flowchart LR
    subgraph Alimentacion ["Alimentación Separada"]
        USB["USB-C (5V a ESP32-S3)"]
        F5V["Fuente Externa 5V / 2A + Bornera Jack DC"]
    end

    subgraph Control ["ESP32-S3-N16R8 (Lógica 3.3 V)"]
        P3V3["3V3"]
        PGND["GND"]
        P17["GPIO 17 (SDA)"]
        P18["GPIO 18 (SCL)"]
        P4["GPIO 4 (ADC1)"]
        P5["GPIO 5* (Control Relé)"]
    end

    subgraph Sensores ["Sensores y Pantalla (3.3 V)"]
        OLED["OLED SSD1306 (0x3C)"]
        SHT["SHT31 (Temp/Hum)"]
        SOIL["Sensor Suelo HW-390"]
    end

    subgraph Potencia ["Etapa de Potencia (5 V)"]
        RELE["Relé HW-307 (JQC3F-05VDC-C)"]
        DIODO["Diodo 1N4007 (antiparalelo)"]
        BOMBA["Minibomba 2100198 (3-6 V)"]
    end

    USB --> Control
    P3V3 --> OLED & SHT & SOIL
    P17 <--> OLED & SHT
    P18 --> OLED & SHT
    SOIL --> P4
    P5 -->|"Verificar polaridad antes"| RELE
    F5V -->|"+5V a VCC y COM"| RELE
    RELE -->|"NO (常开) a Cable Rojo (+)"| BOMBA
    BOMBA -->|"Cable Negro (-) a Bornera (-)"| F5V
    DIODO -.->|"Banda gris al (+)"| BOMBA
    PGND --- F5V
```

---

## 2. Regla de oro antes de empezar (¡Muy importante!)

1. **Desconecta el USB de la ESP32-S3 y desconecta la fuente externa de 5 V** mientras conectas o mueves cualquier cable.
2. **Los positivos NO se mezclan:**
   - **Riel `3.3 V`:** alimenta **solo** la OLED, el SHT31 y el sensor de suelo.
   - **Riel `5 V` externo:** alimenta **solo** el `VCC` del módulo relé y el tornillo `COM` hacia la bomba.
   - **Nunca** conectes `5 V` a un pin de entrada de la ESP32-S3 ni al riel `3.3 V`.
3. **Los negativos (`GND`) SÍ se unen todos:**
   - El `GND` de la ESP32-S3, el `-` de la fuente externa de 5 V y los `GND` de todos los módulos comparten la misma referencia de tierra (`0 V`).

---

## 3. Mapa exacto de tu ESP32-S3-N16R8 (lado izquierdo)

Mirando tu placa con la antena arriba y los puertos USB-C abajo, todos los pines que usamos están en la **fila izquierda**:

| Pin en serigrafía | Función en este proyecto | Dónde va conectado |
| :--- | :--- | :--- |
| **`3V3`** *(1.º arriba)* | Salida `3.3 V` | Al **riel `+` superior** de la protoboard (para OLED, SHT31 y sensor de suelo) |
| **`4`** | Entrada analógica `ADC1` | Al pin **`AOUT`** del sensor capacitivo de suelo |
| **`5`** *(candidato)* | Salida digital relé | Al pin **`IN`** del módulo relé *(conectar solo después del paso 5.4)* |
| **`17`** | Bus I2C `SDA` | A una fila libre de la protoboard (ej. **Fila 10** — compartida por OLED y SHT31) |
| **`18`** | Bus I2C `SCL` | A otra fila libre de la protoboard (ej. **Fila 12** — compartida por OLED y SHT31) |
| **`GND`** *(abajo)* | Tierra común | Al **riel `-` superior** de la protoboard |

*(Nota: no uses los pines `3`, `46`, `0`, `45`, `35`, `36`, `37`, `19`, `20` ni `5Vin` como salida).*

---

## 4. Paso a paso: Armado de la protoboard (Parte lógica a 3.3 V)

Usa una protoboard estándar (400 u 830 puntos), aprovechando **los rieles superiores para `3.3 V` / `GND`** y **los rieles inferiores para `5 V` / `GND`**:

### Paso 4.1 — Preparar los rieles de alimentación
1. Conecta **`3V3`** de la ESP32-S3 → al **riel `+` superior** (solo tendrá `3.3 V`).
2. Conecta **`GND`** de la ESP32-S3 → al **riel `-` superior** (`GND común`).
3. Coloca un cable negro puenteando el **riel `-` superior** con el **riel `-` inferior** (así ambos lados de la protoboard tienen `GND común`).
4. **No** puentees el riel `+` superior (`3.3 V`) con el riel `+` inferior (`5 V`).

### Paso 4.2 — Crear el bus I2C compartido (Filas 10 y 12)
1. Conecta **`GPIO 17`** de la ESP32-S3 → a la **Fila 10** de la protoboard (esta fila será **`SDA`**).
2. Conecta **`GPIO 18`** de la ESP32-S3 → a la **Fila 12** de la protoboard (esta fila será **`SCL`**).

### Paso 4.3 — Conectar la Pantalla OLED (`SSD1306`, dirección `0x3C`)
- `VDD` → **Riel `+` superior (`3.3 V`)**
- `GND` → **Riel `-` superior (`GND`)**
- `SDA` → **Fila 10 (`SDA`)**
- `SCK` → **Fila 12 (`SCL`)** *(recuerda que `SCK` en esta OLED es `SCL`)*

### Paso 4.4 — Conectar el Sensor Ambiental `SHT31`
- `VCC` → **Riel `+` superior (`3.3 V`)**
- `GND` → **Riel `-` superior (`GND`)**
- `SDA` → **Fila 10 (`SDA`)**
- `SCL` → **Fila 12 (`SCL`)**

### Paso 4.5 — Conectar el Sensor Capacitivo de Suelo (`HW-390`)
- `VCC` → **Riel `+` superior (`3.3 V`)**
- `GND` → **Riel `-` superior (`GND`)**
- `AOUT` → directo a **`GPIO 4`** de la ESP32-S3 *(o mediante una fila libre, ej. Fila 15)*

---

## 5. Paso a paso: Relé `HW-307`, Fuente Externa 5 V y Bomba

### Paso 5.1 — Conectar la bornera de la fuente externa (5 V / 2 A)
Con la fuente **desenchufada de la pared**:
1. Atornilla un cable rojo (macho en el otro extremo) al tornillo **`(+)`** de la bornera Jack DC → llévalo al **riel `+` inferior (`5 V`)** de la protoboard.
2. Atornilla un cable negro al tornillo **`(-)`** de la bornera Jack DC → llévalo al **riel `-` inferior (`GND`)** de la protoboard.

### Paso 5.2 — Alimentar el módulo relé `HW-307` (lado de 3 pines)
Mirando tu foto del `HW-307`, los pines de control están en este orden: **`IN` (arriba), `GND` (medio), `VCC` (abajo)**:
1. `VCC` del relé → **Riel `+` inferior (`5 V`)**.
2. `GND` del relé → **Riel `-` inferior (`GND`)**.
3. Deja **`IN` suelto por un momento** para comprobar la polaridad en el Paso 5.4.

### Paso 5.3 — Conectar la minibomba `2100198` y el diodo `1N4007` (lado de 3 tornillos)
Mirando los 3 tornillos azules de arriba hacia abajo (con el texto `HW-307` abajo):

| Posición del tornillo | Etiqueta china | Significado | Qué se atornilla aquí |
| :--- | :--- | :--- | :--- |
| **Superior** | `常开` | **NO** (*Normally Open*) | **Cable rojo (`+`) de la bomba** |
| **Medio** | `公共端` | **COM** (*Common*) | Cable desde el **riel `+` inferior (`+5 V`)** *(o directo desde el `(+)` de la bornera)* |
| **Inferior** | `常闭` | **NC** (*Normally Closed*) | **Vacío (sin conectar)** |

Y el **cable negro (`-`) de la bomba**:
- Atorníllalo directo al tornillo **`(-)` de la bornera de 5 V** *(junto con el cable negro que va al riel `GND`)*.

**Colocación del diodo `1N4007` (protección contra picos de la bomba):**
- Si usas dos filas libres de la protoboard (o una regleta) para unir la bomba, conecta el diodo **en paralelo** con la bomba respetando el sentido:
  - **Lado con la banda gris/plateada (cátodo)** → unido al **cable rojo (`+`) de la bomba** (el que viene de `NO`).
  - **Lado todo negro (ánodo)** → unido al **cable negro (`-`) de la bomba** (el que va a `GND` / `-`).
- *¡Cuidado!* Nunca pongas la banda gris hacia `-` ni el lado negro hacia `+`, porque haría un cortocircuito al encender la bomba.

---

### Paso 5.4 — Prueba de polaridad del relé ANTES de conectarlo a `GPIO 5`
Con la **bomba aún desconectada** (o sin agua no la enciendas más de un instante) y el pin `IN` todavía suelto:
1. Enchufa la fuente externa de 5 V y conecta el USB de la ESP32-S3 (para que `GND` y `3V3` estén activos).
2. El LED rojo (`电源`) del relé debe encender.
3. Toma un cable puente conectado a **`IN`** del relé y tócalo un segundo contra **`3V3`** y luego contra **`GND`**:
   - **Caso A (Activo en `HIGH`, el más común en `HW-307`):** Si hace *clic* y enciende el LED verde al tocar **`3V3`**, entonces es seguro conectarlo directo a **`GPIO 5`** (`RELAY_ACTIVE_LEVEL = HIGH`).
   - **Caso B (Activo en `LOW`):** Si hace *clic* al tocar **`GND`**:
     - Si tienes multímetro, mide el voltaje entre `IN` (al aire) y `GND`.
     - Si mide `<= 3.3 V`, puede ir directo a `GPIO 5` (`RELAY_ACTIVE_LEVEL = LOW`).
     - Si mide `> 3.5 V` (cerca de `5 V`), **NO lo conectes directo a `GPIO 5`**; usa la etapa protectora con el transistor NPN (`2N2222`/`BC547`) y resistencia `1 kΩ`:
       ```text
       GPIO 5 ──[ R 1kΩ ]──> Base (B) del transistor NPN
                             Colector (C) ──> Pin IN del relé
                             Emisor (E)   ──> GND común
       ```
       *(En ese montaje, `GPIO 5 = HIGH` satura el transistor, lleva `IN` a `GND` y activa el relé protegiendo el pin de la ESP32-S3).*

---

## 6. Armazón físico y montaje hidráulico

![Disposición física del armazón](docs/diagrama_armazon.svg)

### Cómo ubicar físicamente cada parte
1. **Zona Seca (caja plástica o base elevada aparte de la maceta):**
   - Coloca dentro o fijados sobre una base seca la **ESP32-S3**, la **protoboard**, el **módulo relé `HW-307`** y la **bornera de 5 V**.
   - Deja la **pantalla OLED** visible al frente (o en una pequeña ventana/soporte) para leer humedad, temperatura, modo y estado de la bomba sin abrir la caja.
   - Saca por una ranura lateral o trasera los cables hacia los sensores y hacia la bomba, evitando que queden tensos o colgando sobre agua.
2. **Depósito de agua y manguera (prevención de efecto sifón):**
   - Coloca la **minibomba `2100198`** completamente sumergida en el fondo del recipiente de agua.
   - Conecta la **manguera flexible** a la boquilla de salida y fíjala con una brida o clip en el borde de la maceta.
   - **Muy importante:** la punta de salida de la manguera en la maceta debe quedar **en el aire, por encima del sustrato y por encima del nivel máximo del agua del depósito**; si la punta quedara metida dentro de tierra muy mojada por debajo del nivel del tanque, el agua podría seguir goteando por efecto sifón incluso con la bomba apagada.
3. **Ubicación de los sensores en la maceta:**
   - **Sensor capacitivo de suelo (`HW-390`):** clávalo verticalmente en el sustrato a unos centímetros de la zona donde cae el agua (para medir humedad real y no el chorro directo), introduciendo **únicamente la parte inferior de las pistas** y dejando los componentes electrónicos superiores fuera de la tierra y protegidos de salpicaduras.
   - **Sensor `SHT31`:** colócalo cerca de la planta a media altura, en un punto aireado pero **protegido de riego directo o sol directo**.

---

## 7. Checklist rápido antes de dar energía por primera vez

- [ ] El riel `+` superior (`3.3 V`) y el riel `+` inferior (`5 V`) están **completamente separados**.
- [ ] Todos los `GND` (ESP32, fuente 5 V, OLED, SHT31, sensor de suelo y relé) están unidos al riel `-`.
- [ ] `OLED` y `SHT31` están en `3.3 V` con `SDA -> Fila 10 (GPIO 17)` y `SCL/SCK -> Fila 12 (GPIO 18)`.
- [ ] El sensor de suelo está en `3.3 V` con `AOUT -> GPIO 4`.
- [ ] El tornillo `NC` (`常闭`) del relé está vacío, `COM` (`公共端`) recibe `+5 V` y `NO` (`常开`) va al cable rojo (`+`) de la bomba.
- [ ] El diodo `1N4007` tiene su **banda gris hacia el cable rojo (`+`)** de la bomba y el lado negro hacia el **cable negro (`-`)**.
- [ ] La bomba está **sumergida en agua** (nunca encenderla en seco por tiempo prolongado) y toda la electrónica está seca y alejada de salpicaduras.
- [ ] Ya verificaste la polaridad de `IN` (Paso 5.4) antes de conectar `GPIO 5`.
