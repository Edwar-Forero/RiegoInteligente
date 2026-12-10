# Guía Paso a Paso de Armado y Conexiones — Regador Inteligente

Esta guía está adaptada **exactamente a tu montaje físico con dos protoboards de 830 puntos unidas lado a lado**, tu **ESP32-S3-N16R8**, el módulo relé **`HW-307`** con etapa protectora **`2N2222A` + `1 kΩ`**, el diodo **`RL207`** y la minibomba **`2100198`** alimentada por tu cargador de **`5.0 V / 2.0 A`**.

> **Guía gráfica interactiva:** abre el archivo [`docs/guia_armado_visual.html`](docs/guia_armado_visual.html) en tu navegador (Chrome o Edge) para ver cada paso iluminado hueco por hueco sobre tus dos protoboards.

---

## 1. Conteo exacto de cables Dupont que necesitas

Como tu **ESP32-S3-N16R8** ya está insertada en la protoboard (dejando huecos hembra libres a sus lados) y la protoboard recibe pines macho, este es el inventario real cable por cable:

| Tipo de cable | Cantidad exacta | Para qué se usa |
| :--- | :--- | :--- |
| **Padre a Padre** (`Macho - Macho`) | **10 cables** *(+2 si usas bornera Jack DC en la fuente = **12**; +3 si el sensor de suelo trae cable terminado en hembra = **13–15**)* | Puentes entre huecos de protoboard, rieles de alimentación, unión `GND`, driver `2N2222A`, tornillos `COM`/`NO` del relé y bus I2C hacia la ESP32. |
| **Padre a Madre** (`Macho - Hembra`) | **14 cables** *(o **11** si tu sensor de suelo ya incluye su propio cable de 3 hilos hembra)* | Conectar módulos con pines macho hacia los huecos de la protoboard: Relé `HW-307` (`3`), OLED (`4`), SHT31 (`4`) y Sensor de suelo (`3`). |
| **Madre a Madre** (`Hembra - Hembra`) | **0 cables** | No se necesita ninguno porque la ESP32-S3 y todos los nodos intermedios pasan por la protoboard. |

### Desglose detallado de cada cable
- **10 cables `Macho - Macho`:**
  1. `g21` (ESP32 GND) → Riel `-` azul izquierdo *(entre filas 1 y 30)*
  2. `g1` (ESP32 3V3) → Riel `+` rojo izquierdo *(entre filas 1 y 30)*
  3. Riel `-` azul izquierdo (fila `28`) → Riel `-` azul derecho (fila `28`) *(puente GND común)*
  4. `j20` (Emisor `2N2222A`) → Riel `-` azul derecho
  5. `j18` (Resistencia `1 kΩ`) → `g5` (ESP32 `GPIO 5`)
  6. Riel `+` rojo derecho (`+5 V`) → tornillo **`COM` (`公共端`)** del relé
  7. Tornillo **`NO` (`常开`)** del relé → `j25` (`+` bomba / cátodo `RL207`)
  8. `j26` (`-` bomba / ánodo `RL207`) → Riel `-` azul derecho
  9. `g10` (ESP32 `GPIO 17`) → `g24` (fila `24` izquierda = Bus `SDA`)
  10. `g11` (ESP32 `GPIO 18`) → `g25` (fila `25` izquierda = Bus `SCL`)
  - *(Opcionales: **+2** `Macho-Macho` si conectas la fuente 5 V mediante bornera con tornillos; **+3** `Macho-Macho` si el sensor de suelo viene con cable de 3 hembras).*
- **14 cables `Macho - Hembra`:**
  - **Relé `HW-307` (3):** `IN` → `j22` derecha, `GND` → Riel `-` azul derecho, `VCC` → Riel `+` rojo derecho.
  - **Pantalla OLED (4):** `VDD` → Riel `+` rojo izq, `GND` → Riel `-` azul izq, `SDA` → `h24` izq, `SCK` → `h25` izq.
  - **Sensor SHT31 (4):** `VCC` → Riel `+` rojo izq, `GND` → Riel `-` azul izq, `SDA` → `i24` izq, `SCL` → `i25` izq.
  - **Sensor de suelo (3):** `VCC` → Riel `+` rojo izq, `GND` → Riel `-` azul izq, `AOUT` → `g4` izq (ESP32 `GPIO 4`).

---

## 2. Cómo está ubicada tu ESP32-S3 en las dos protoboards

Tu ESP32-S3-N16R8 quedó montada **a caballo entre las dos protoboards**, usando las **filas `1` a `21`**:
- **Protoboard IZQUIERDA (Zona lógica `3.3 V`):** todos los pines izquierdos de la ESP32 están en la columna **`j` (`j1` a `j21`)**, dejando **4 huecos libres (`f, g, h, i`)** en cada fila:
  - Fila `1` (`g1`): **`3V3`**
  - Fila `4` (`g4`): **`GPIO 4`** (entrada ADC1 del sensor de suelo)
  - Fila `5` (`g5`): **`GPIO 5`** (control hacia resistencia `1 kΩ` + `2N2222A`)
  - Fila `10` (`g10`): **`GPIO 17`** (bus I2C `SDA`)
  - Fila `11` (`g11`): **`GPIO 18`** (bus I2C `SCL`)
  - Fila `21` (`g21`): **`GND`**
- **Protoboard DERECHA (Zona de potencia `5 V`):** los pines derechos de la ESP32 están en `a1..a22`. Las columnas **`f, g, h, i, j`** de la protoboard derecha quedan libres y totalmente separadas para el relé, transistor, diodo y bomba.

> **¡Regla clave de tu protoboard!** Las líneas roja (`+`) y azul (`-`) de los bordes tienen un corte a la mitad (entre la fila `30` y la `31`). Por eso **todas las conexiones se hacen entre las filas `1` y `30`** (en la mitad superior, donde todo el riel es continuo).

![Diagrama completo de cableado](docs/diagrama_cableado.svg)

---

## 3. Reglas de oro antes de energizar

1. **Desconecta el USB de la ESP32-S3 y el cargador de `5 V`** mientras conectas o mueves cables.
2. **Los positivos NO se mezclan:**
   - **Riel `+` rojo IZQUIERDO (`1..30`):** solo **`3.3 V`** (OLED, SHT31 y sensor de suelo).
   - **Riel `+` rojo DERECHO (`1..30`):** solo **`+5 V`** del cargador (relé `VCC` y tornillo `COM`).
3. **Todos los `GND` SÍ se unen:** riel `-` azul izquierdo conectado al riel `-` azul derecho.

---

## 4. Paso a paso de conexión (hueco por hueco)

### Paso 1 — Rieles de alimentación (`filas 1..30`)
1. **Lado izquierdo (`3.3 V` y `GND`):**
   - Cable (`Macho-Macho`) de **`g21`** → al **riel `-` azul izquierdo** *(cualquier hueco del `1` al `30`)*.
   - Cable (`Macho-Macho`) de **`g1`** → al **riel `+` rojo izquierdo** *(cualquier hueco del `1` al `30`)*.
2. **Unir ambos `GND`:**
   - Cable (`Macho-Macho`) desde el **riel `-` azul izquierdo (fila `28`)** → al **riel `-` azul derecho (fila `28`)**.
3. **Fuente externa `5.0 V / 2.0 A` (en el lado derecho):**
   - Cable **`+5 V`** del cargador → al **riel `+` rojo derecho** *(entre `1` y `30`)*.
   - Cable **`-` (`GND`)** del cargador → al **riel `-` azul derecho** *(entre `1` y `30`)*.

---

### Paso 2 — Etapa de control del relé (`2N2222A 331` + `1 kΩ` + `HW-307`)
En la **protoboard DERECHA** (sección **`f-g-h-i-j`**):

1. Inserta el transistor **`2N2222A 331`** en **`h20`**, **`h21`**, **`h22`**, con su **cara plana mirando hacia la IZQUIERDA (hacia la ESP32-S3)**:
   - **`h20` (pata de arriba = Emisor):** cable (`Macho-Macho`) de **`j20`** → al **riel `-` azul derecho** (`GND`).
   - **`h21` (pata del medio = Base):** inserta una pata de la **resistencia `1 kΩ`** en **`g21`** y la otra pata en **`g18`**.
   - Cable (`Macho-Macho`) de **`j18`** → hasta **`g5`** (en la protoboard izquierda, `GPIO 5`).
   - **`h22` (pata de abajo = Colector):** cable (`Macho-Hembra`) de **`j22`** → al pin **`IN`** del relé `HW-307`.
2. Alimenta el módulo relé `HW-307`:
   - Pin **`VCC`** del relé → (`Macho-Hembra`) al **riel `+` rojo derecho** (`+5 V`).
   - Pin **`GND`** del relé → (`Macho-Hembra`) al **riel `-` azul derecho** (`GND`).

---

### Paso 3 — Bomba `2100198` + Diodo `RL207`
*(Mirando los 3 tornillos azules del relé `HW-307` de arriba hacia abajo, con `HW-307` abajo: **arriba = `NO` (`常开`)**, **medio = `COM` (`公共端`)**, **abajo = `NC` (`常闭`)**)*:

1. Cable (`Macho-Macho`) del **riel `+` rojo derecho (`+5 V`)** → atornillado en **`COM` (`公共端`, medio)**.
2. Cable (`Macho-Macho`) del tornillo **`NO` (`常开`, arriba)** → a **`j25`** de la protoboard derecha. *(El tornillo inferior `NC` queda vacío).*
3. Coloca el diodo **`RL207`** entre las filas `25` y `26` de la protoboard derecha:
   - Pata con la **banda gris/plateada (cátodo)** → en **`h25`**.
   - Pata **todo negra (ánodo)** → en **`h26`**.
4. Conecta la **bomba** (sumergida en un recipiente con agua):
   - **Cable rojo (`+`)** de la bomba → en **`g25`** *(junto al lado gris del `RL207` y `NO`)*.
   - **Cable negro (`-`)** de la bomba → en **`g26`** *(junto al lado negro del `RL207`)*.
5. Cable (`Macho-Macho`) de **`j26`** → al **riel `-` azul derecho** (`GND`).

> **Prueba recomendada antes de seguir:** conecta `5 V` y USB, sube **`env:test_pump`**, abre el Serial Monitor (`115200`) y envía **`1`** (enciende máx. 5 s) y **`0`** (apaga).

---

### Paso 4 — Pantalla OLED, Sensor `SHT31` y Sensor de suelo (`3.3 V`)
*(Con USB y cargador desconectados, en la **protoboard IZQUIERDA**, lado `f-g-h-i-j`)*:

1. **Crear el bus I2C en filas `24` (`SDA`) y `25` (`SCL`):**
   - Cable (`Macho-Macho`) de **`g10`** (`GPIO 17`) → **`g24`** (`SDA`).
   - Cable (`Macho-Macho`) de **`g11`** (`GPIO 18`) → **`g25`** (`SCL`).
2. **Conectar la Pantalla OLED (`0x3C`):**
   - `VDD` → **riel `+` rojo izquierdo** (`3.3 V`)
   - `GND` → **riel `-` azul izquierdo** (`GND`)
   - `SDA` → **`h24`**
   - `SCK` → **`h25`**
3. **Conectar el Sensor `SHT31`:**
   - `VCC` → **riel `+` rojo izquierdo** (`3.3 V`)
   - `GND` → **riel `-` azul izquierdo** (`GND`)
   - `SDA` → **`i24`**
   - `SCL` → **`i25`**
4. **Conectar el Sensor Capacitivo de Suelo (`HW-390`):**
   - `VCC` → **riel `+` rojo izquierdo** (`3.3 V`)
   - `GND` → **riel `-` azul izquierdo** (`GND`)
   - `AOUT` → **`g4`** (`GPIO 4`)

---

## 5. Armazón físico y montaje hidráulico

![Disposición física del armazón](docs/diagrama_armazon.svg)

1. **Zona Seca:** coloca las protoboards, el relé y la bornera/conexiones de `5 V` en una base elevada o caja plástica alejada de salpicaduras, dejando la OLED visible al frente.
2. **Depósito de agua y manguera:** mantén la bomba sumergida en el fondo del depósito y fija la punta de salida de la manguera en la maceta **por encima del nivel máximo de agua del tanque** para evitar que siga goteando por efecto sifón al apagar.
3. **Sensores en maceta:** clava el sensor de suelo solo hasta la zona de medición (electrónica superior fuera de la tierra y del chorro directo) y ubica el `SHT31` cerca de la planta sin mojarlo.

---

## 6. Checklist final antes de subir el firmware completo (`env:esp32-s3-devkitm-1`)

- [ ] No hay cables después de la fila `30` en los rieles laterales (o se puenteó el corte central).
- [ ] El riel `+` izquierdo (`3.3 V`) y el riel `+` derecho (`5 V`) están totalmente separados.
- [ ] Ambos rieles `-` azules (`GND`) están unidos entre sí (fila `28`).
- [ ] El `2N2222A` tiene su cara plana mirando a la izquierda (`h20` = Emisor a GND, `h21` = Base a `1 kΩ`, `h22` = Colector a `IN`).
- [ ] La banda gris del diodo `RL207` está en `h25` (lado `+` rojo de la bomba) y el lado negro en `h26` (`-` negro).
- [ ] La prueba `env:test_pump` funcionó correctamente con agua.
- [ ] Al subir `env:esp32-s3-devkitm-1`, te conectas al Wi-Fi **`RiegoInteligente-AP`** (clave **`riego1234`**) y abres **`http://192.168.4.1`**.
