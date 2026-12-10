# Proyecto: Regador inteligente con ESP32-S3

## 1. Descripción general

Se desarrollará un sistema de riego inteligente capaz de supervisar las
condiciones del suelo y del ambiente, mostrar las mediciones en una
pantalla OLED y activar una minibomba de agua cuando la humedad del
suelo indique que la planta necesita riego.

El sistema tendrá como controlador principal una placa ESP32-S3 N16R8.
se desarrollará utilizando la
extensión PlatformIO, con el framework Arduino para ESP32.

La primera versión se enfocará en lograr un funcionamiento local,
estable y seguro: lectura de sensores, visualización, control automático
de la bomba y una interfaz web local para consultar el estado del
sistema. La lógica deberá estar organizada por módulos para facilitar
futuras mejoras.

> Estado actual: **Sistema funcional completo e integrado.** Los pines GPIO, la dirección I2C de la OLED (`0x3C`), la polaridad del relé mediante etapa NPN (`2N2222A` + `1 kΩ`), la calibración real del sensor de suelo y la interfaz web local ya fueron validados físicamente sobre el montaje real.

## 2. Objetivos

### Objetivo general

Construir un sistema de riego automatizado que mida la humedad del
suelo, supervise temperatura y humedad ambiental, y controle una bomba
de agua según umbrales configurables.

### Objetivos específicos

-   Medir la humedad del suelo mediante un sensor capacitivo.
-   Medir la temperatura y humedad relativa del ambiente mediante el
    sensor SHT31.
-   Mostrar las mediciones y el estado del riego en una pantalla OLED.
-   Activar y detener una minibomba mediante un módulo de relé.
-   Permitir consultar el estado del sistema desde una página web local.
-   Permitir configurar el umbral de humedad y el modo de
    funcionamiento.
-   Incorporar protecciones de software para evitar riegos excesivos o
    activaciones continuas.
-   Mantener el código modular, legible y fácil de ampliar.

## 3. Inventario de hardware disponible

  ---------------------------------------------------------------------------------
                N.º Componente    Referencia /     Características   Función
                                  identificación   conocidas         
  ----------------- ------------- ---------------- ----------------- --------------
                  1 Placa de      ESP32-S3 N16R8   16 MB Flash y 8   Control
                    desarrollo                     MB PSRAM, según   principal
                                                   la identificación 
                                                   de la placa       

                  2 Sensor        Capacitive Soil  Salida analógica; Medir humedad
                    capacitivo de Moisture Sensor  revisar la        del sustrato
                    humedad del   V2.0.0.0;        serigrafía exacta 
                    suelo         comúnmente       de la placa       
                                  comercializado                     
                                  como HW-390                        

                  3 Sensor        SHT31; placa     Temperatura y     Medir
                    ambiental     marcada          humedad relativa; condiciones
                                  SHT3X-DIS        I2C; pines VCC,   ambientales
                                                   GND, SDA y SCL    

                  4 Pantalla OLED GMO09605 V4.3    0.96 pulgadas,    Mostrar
                                                   128 × 64 píxeles, mediciones y
                                                   controlador       estado
                                                   SSD1306, I2C,     
                                                   alimentación      
                                                   indicada de       
                                                   3.3--5 V          

                  5 Módulo de     Relé             Bobina de 5 VDC;  Conmutar la
                    relé          JQC3F-05VDC-C    un canal;         alimentación
                                                   terminales COM,   de la bomba
                                                   NO y NC;          
                                                   capacidad impresa 
                                                   en el relé        

                  6 Minibomba     Referencia       Bomba sumergible  Impulsar el
                    sumergible    impresa 2100198  de 3--6 V         agua
  ---------------------------------------------------------------------------------

### Material que todavía debe verificarse o conseguirse

-   Fuente externa regulada para la bomba, con tensión compatible de
    3--6 V y corriente suficiente para el arranque de la bomba. La
    corriente requerida debe comprobarse en la etiqueta o ficha técnica;
    no se debe asumir.
-   Alimentación estable de 5 V para el módulo de relé, si la placa del
    módulo la requiere.
-   Cables Dupont y protoboard para pruebas de baja tensión.
-   Manguera adecuada para la salida de la bomba y un depósito de agua.
-   Elementos para sujetar y proteger la electrónica de salpicaduras.
-   Cable USB de datos para programar la ESP32-S3.

No se debe alimentar la bomba desde un pin GPIO ni asumir que el pin de
3.3 V de la ESP32 puede suministrar la corriente necesaria.

## 4. Arquitectura funcional

El sistema se dividirá en cinco bloques:

1.  **Adquisición de datos:** lee el sensor capacitivo y el SHT31.
2.  **Procesamiento:** filtra las lecturas, convierte la lectura del
    sensor de suelo a porcentaje calibrado y determina si hace falta
    regar.
3.  **Control:** activa o desactiva el relé respetando límites de
    tiempo, histéresis y condiciones de seguridad.
4.  **Visualización local:** actualiza la pantalla OLED con las
    mediciones y el estado.
5.  **Interfaz web:** publica una página local para consultar las
    mediciones y, si se habilita, modificar parámetros y seleccionar el
    modo manual/automático.

Flujo general:

``` text
Sensor de humedad del suelo ─┐
                             ├─> ESP32-S3 ─> Procesamiento y reglas
Sensor SHT31 (I2C) ──────────┘                    │
                                                  ├─> Pantalla OLED (I2C)
                                                  ├─> Página web local (Wi-Fi)
                                                  └─> Módulo de relé ─> Bomba
```

La pantalla OLED y el SHT31 compartirán el bus I2C si sus direcciones y
conexiones lo permiten. El sensor de humedad del suelo utilizará una
entrada ADC compatible.

## 5. Comportamiento esperado

### 5.1 Lectura de sensores

-   Leer periódicamente el valor analógico del sensor capacitivo.
-   Tomar varias muestras y calcular un promedio o filtro sencillo para
    reducir fluctuaciones.
-   Leer temperatura y humedad relativa del SHT31.
-   Comprobar que las lecturas sean válidas. Si un sensor falla, mostrar
    el error y evitar decisiones automáticas basadas en datos inválidos.

### 5.2 Calibración de humedad del suelo

El sensor capacitivo no entrega directamente un porcentaje universal de
humedad. Sus valores dependen del sensor, el suelo, la alimentación y la
instalación.

Se deben registrar dos valores reales:

-   `SOIL_DRY_RAW`: lectura del sensor en el sustrato seco de
    referencia.
-   `SOIL_WET_RAW`: lectura del sensor en el mismo tipo de sustrato
    después de humedecerlo adecuadamente.

Con esos valores se calculará un porcentaje aproximado entre 0 y 100. La
dirección de la conversión debe verificarse con las mediciones reales,
porque el valor ADC puede aumentar o disminuir al humedecerse el suelo.

No se debe copiar una calibración genérica de Internet como si fuera
válida para este sensor. La parte electrónica del sensor no debe
sumergirse en agua; se debe introducir únicamente la zona de medición en
el sustrato según las indicaciones del fabricante.

### 5.3 Riego automático

El control automático utilizará dos umbrales para implementar
histéresis:

-   `SOIL_START_THRESHOLD`: por debajo de este porcentaje, se solicita
    riego.
-   `SOIL_STOP_THRESHOLD`: al alcanzar este porcentaje, se detiene el
    riego.

El umbral de parada debe ser mayor que el umbral de inicio. Esto evita
que la bomba esté encendiéndose y apagándose continuamente alrededor de
un único valor.

Ejemplo inicial, únicamente para probar la lógica y no como calibración
agronómica definitiva:

-   Iniciar riego si la humedad calculada baja de 35 %.
-   Detener el riego cuando alcance 50 %.

Los valores definitivos ya fueron calibrados inicialmente con plantas reales (`SOIL_DRY_RAW = 3250`, `SOIL_WET_RAW = 1220`, `SOIL_START_THRESHOLD_PCT = 30 %`, `SOIL_STOP_THRESHOLD_PCT = 55 %`), y tanto los umbrales como la duración del pulso (`1–30 s` según el tamaño de la matera) se pueden ajustar desde la interfaz web.

### 5.4 Protecciones de la bomba

El firmware debe incluir, como mínimo:

-   Tiempo máximo continuo de funcionamiento de la bomba
    (`MAX_PUMP_RUNTIME_MS`).
-   Tiempo de espera entre ciclos (`PUMP_COOLDOWN_MS`).
-   Apagado de la bomba al iniciar el ESP32.
-   Apagado ante lecturas inválidas del sensor de suelo.
-   Apagado ante errores críticos.
-   Estado de salida seguro si se reinicia el controlador.
-   Modo manual con límite de tiempo; no debe permitir dejar la bomba
    encendida indefinidamente.
-   La bomba debe permanecer apagada por defecto hasta que el sistema
    haya inicializado sensores y configuración.

El sistema no debe depender de que el usuario cierre una página web para
detener la bomba: el límite de tiempo debe ejecutarse en el propio
ESP32.

### 5.5 Modos de operación

-   **Automático:** el sistema decide cuándo regar usando la humedad del
    suelo y las protecciones.
-   **Manual:** el usuario solicita encender o apagar la bomba desde la
    interfaz. La orden manual también debe respetar el tiempo máximo y
    las condiciones de seguridad.
-   **Desactivado:** la bomba permanece apagada, aunque los sensores y
    la visualización continúan funcionando.

Al reiniciar, el sistema debe iniciar en modo seguro y con la bomba
apagada. No se debe restaurar automáticamente una orden anterior de
bomba encendida.

## 6. Pantalla OLED

La pantalla GMO09605 V4.3 utiliza el controlador SSD1306, resolución de
128 × 64 e interfaz I2C.

Se propone mostrar una pantalla principal con:

-   Humedad del suelo en porcentaje.
-   Temperatura ambiental en °C.
-   Humedad ambiental en porcentaje.
-   Modo actual: AUTO, MANUAL o OFF.
-   Estado de la bomba: ENCENDIDA o APAGADA.
-   Indicador de error cuando un sensor no responda.

Debido al tamaño limitado, la información se distribuirá en líneas y se
evitarán textos demasiado largos.

La dirección I2C de la pantalla debe detectarse durante la puesta en
marcha; no debe asumirse sin escanear el bus. En módulos SSD1306 suele
encontrarse una dirección como 0x3C o 0x3D, pero debe comprobarse.

## 7. Sensor SHT31

El módulo identificado como SHT3X-DIS contiene un sensor de la familia
SHT3x y el componente está marcado como SHT31, de acuerdo con la
inspección visual.

Se comunicará mediante I2C y entregará:

-   Temperatura ambiental en grados Celsius.
-   Humedad relativa ambiental en porcentaje.

La dirección I2C debe comprobarse con un escáner. En esta familia son
comunes 0x44 y 0x45, dependiendo de la configuración del módulo.

La temperatura y humedad ambiental se mostrarán en la OLED y en la
interfaz web. En la primera versión no serán el criterio principal para
activar la bomba: la decisión de riego se basará en la humedad del
suelo.

## 8. Conexiones eléctricas: criterios y precauciones

Todavía no se deben fijar números de GPIO en el firmware. Primero hay
que identificar el pinout exacto de la placa ESP32-S3 y escoger pines
que sean compatibles con ADC, I2C y control digital.

### 8.1 Bus I2C

La pantalla OLED y el SHT31 pueden compartir:

-   SDA de la ESP32-S3 con SDA de ambos módulos.
-   SCL de la ESP32-S3 con SCL de ambos módulos.
-   GND común.
-   Alimentación compatible con cada módulo.

Hay que comprobar las direcciones I2C para confirmar que no exista
conflicto. También se debe verificar el voltaje de las resistencias
pull-up de los módulos: las líneas SDA y SCL conectadas a la ESP32-S3 no
deben elevarse a 5 V.

### 8.2 Sensor capacitivo

-   Alimentar preferentemente a 3.3 V durante la integración con la
    ESP32-S3, si el módulo funciona correctamente a ese voltaje.
-   Conectar GND con GND.
-   Conectar la salida analógica a un GPIO con ADC.
-   Verificar con multímetro que la salida analógica nunca supere el
    máximo permitido por el pin ADC de la ESP32-S3.
-   No conectar la salida analógica a un pin digital cualquiera.

### 8.3 Relé y bomba

El módulo de relé mostrado utiliza un relé con bobina de 5 V. Antes de
conectarlo al ESP32 se debe verificar cómo se alimenta el módulo y si su
entrada IN reconoce correctamente una señal lógica de 3.3 V. No todos
los módulos de relé de 5 V son compatibles directamente con lógica de
3.3 V.

La bomba es de 3--6 V y debe usar una fuente externa adecuada. No debe
conectarse directamente a la ESP32 ni alimentarse desde su regulador.

Para las pruebas iniciales, mantener todo el circuito de la bomba en
**baja tensión DC**, usando únicamente una fuente de baja tensión
apropiada. No manipular ni cablear tensión de red. Si se requiere una
instalación conectada a la red eléctrica, debe diseñarla y realizarla
una persona cualificada.

La conexión definitiva del contacto del relé debe verificarse con la
identificación COM/NO/NC y la documentación del módulo. Se recomienda
que, sin alimentación de control, la bomba quede apagada. No se debe
asumir la polaridad activa del relé: puede activarse con nivel LOW o
HIGH y debe comprobarse primero con una prueba segura.

## 9. Desarrollo con PlatformIO

### Herramientas

-   Visual Studio Code.
-   Extensión PlatformIO IDE.
-   Framework Arduino para ESP32.
-   Cable USB de datos (conectado al puerto **UART derecho** de la placa para ver Serial).
-   Monitor serie de PlatformIO (`115200` baudios).

### Configuración implementada (`platformio.ini`)

La placa funcionó correctamente con la definición `esp32-s3-devkitm-1` (reportando `ESP32-S3 rev 2`, `240 MHz`, `16 MB Flash`), separando el entorno principal (`esp32-s3-devkitm-1`, que excluye `src/tests/`) de los entornos aislados de prueba (`test_board`, `test_i2c_scanner`, `test_oled`, `test_sht31`, `test_soil`, `test_pump`):

``` ini
[platformio]
default_envs = esp32-s3-devkitm-1

[common]
platform = espressif32
board = esp32-s3-devkitm-1
framework = arduino
upload_speed = 921600
monitor_speed = 115200

lib_deps =
    adafruit/Adafruit GFX Library
    adafruit/Adafruit SSD1306
    adafruit/Adafruit SHT31 Library
```

### Librerías previstas

-   **Adafruit GFX Library:** funciones gráficas comunes.
-   **Adafruit SSD1306:** control de la pantalla OLED.
-   **Adafruit SHT31 Library:** lectura del sensor SHT31.
-   **Wire:** comunicación I2C, incluida en el framework Arduino.
-   **WiFi:** conexión inalámbrica, incluida en el core ESP32.
-   **WebServer:** servidor HTTP local, incluido en el core
    Arduino-ESP32 para el uso básico.

La lectura analógica del sensor capacitivo se realizará con funciones
ADC del framework, sin necesitar inicialmente una librería externa.

## 10. Organización del código

El proyecto debe dividirse en archivos por responsabilidad. Evitar
concentrar todo el firmware en `main.cpp`.

Estructura implementada:

``` text
riego_inteligente/
├── platformio.ini
├── GUIA_ARMADO_Y_CONEXIONES.md
├── GUIA_PRUEBAS_Y_AVANCE.md
├── README_regador_inteligente.md
├── docs/
│   ├── diagrama_armazon.svg
│   ├── diagrama_cableado.svg
│   ├── guia_armado_visual.html
│   └── Documentacion_Riego_Inteligente.pdf
├── include/
│   ├── config.h
│   ├── pins.h
│   └── types.h
└── src/
    ├── main.cpp
    ├── bus/
    │   ├── i2c_scanner.h
    │   └── i2c_scanner.cpp
    ├── sensors/
    │   ├── sht31_sensor.h
    │   ├── sht31_sensor.cpp
    │   ├── soil_sensor.h
    │   └── soil_sensor.cpp
    ├── actuators/
    │   ├── pump_controller.h
    │   └── pump_controller.cpp
    ├── display/
    │   ├── oled_display.h
    │   └── oled_display.cpp
    ├── control/
    │   ├── irrigation_logic.h
    │   └── irrigation_logic.cpp
    ├── web/
    │   ├── web_server.h
    │   └── web_server.cpp
    └── tests/
        ├── test_board.cpp
        ├── test_i2c_scanner.cpp
        ├── test_oled.cpp
        ├── test_sht31.cpp
        ├── test_soil.cpp
        └── test_pump.cpp
```

### Responsabilidad de cada módulo

**`config.h`** - Umbrales de humedad. - Intervalos de lectura y
actualización. - Tiempo máximo de bomba encendida. - Tiempo de espera
entre riegos. - Dirección I2C, una vez comprobada. - Parámetros
configurables generales.

**`pins.h`** - Definición de GPIO para sensor de suelo, relé, SDA y
SCL. - Los números se completarán después de revisar el pinout real de
la ESP32-S3.

**`types.h`** - Estructuras para guardar mediciones. - Estados del
sistema. - Modos de funcionamiento. - Códigos de error.

**`soil_sensor`** - Inicialización y lectura ADC. - Promedio o filtrado
de muestras. - Calibración seco/húmedo. - Conversión a porcentaje
aproximado. - Detección de valores fuera de rango.

**`pump_controller`** - Inicialización del relé en estado apagado. -
Encendido y apagado de la bomba. - Control del tiempo máximo de
funcionamiento. - Tiempo de espera entre ciclos. - Abstracción de la
polaridad del relé para no repartir esa lógica por todo el código.

**`oled_display`** - Inicialización del SSD1306. - Dibujo de mediciones
y estados. - Mensajes de error. - Actualización periódica sin bloquear
el programa.

**`irrigation_logic`** - Evaluación de los umbrales con histéresis. -
Selección de modo automático, manual o desactivado. - Validación de
sensores. - Aplicación de las reglas de seguridad. - Solicitud de
encendido o apagado al controlador de bomba.

**`web_server`** - Configuración de Wi-Fi. - Página web local. -
Endpoint para consultar las mediciones y estados. - Endpoint para
cambiar el modo. - Endpoint para solicitar encendido/apagado manual, con
límites de seguridad. - Endpoint para modificar umbrales, validando los
valores recibidos.

**`main.cpp`** - Inicialización de módulos. - Coordinación del ciclo
principal. - Ejecución periódica de lecturas, lógica, pantalla y
servidor. - Sin incluir toda la implementación de sensores o actuadores.

## 11. Diseño del ciclo principal

El programa debe ser no bloqueante siempre que sea posible. Evitar usar
`delay()` prolongados porque pueden retrasar la atención del servidor
web y las protecciones de la bomba.

Esquema conceptual:

``` cpp
void setup() {
    iniciarSerial();
    configurarBombaApagada();
    iniciarI2C();
    iniciarSensores();
    iniciarPantalla();
    iniciarWiFi();
    iniciarServidorWeb();
    cargarConfiguracionSegura();
}

void loop() {
    atenderServidorWeb();

    if (esMomentoDeLeerSensores()) {
        leerSensorSuelo();
        leerSHT31();
        validarYActualizarMediciones();
    }

    evaluarModoYReglasDeRiego();
    actualizarProteccionesDeBomba();
    actualizarPantallaSiCorresponde();
}
```

Este fragmento es una guía de arquitectura, no código final compilable.
Las funciones se implementarán en sus respectivos módulos.

## 12. Interfaz web local

Se propone una página web sencilla, adaptable a computador y teléfono,
servida directamente por la ESP32-S3.

### Panel principal

Debe presentar:

-   Humedad del suelo.
-   Temperatura ambiental.
-   Humedad ambiental.
-   Estado de conexión de los sensores.
-   Estado de la bomba.
-   Modo de operación.
-   Última actualización.

### Controles

-   Seleccionar automático, manual o desactivado.
-   Encender y apagar la bomba en modo manual.
-   Configurar umbral de inicio y parada.
-   Mostrar mensajes cuando se alcance el tiempo máximo de riego o
    exista un error.

### Conectividad

Para la primera prueba se puede usar modo **Access Point (AP)**: la
ESP32 crea una red Wi-Fi propia y el usuario se conecta a ella para
abrir el panel local. Posteriormente se puede agregar modo **Station
(STA)** para conectarse a la red Wi-Fi del lugar.

Las credenciales no deben quedar publicadas en el repositorio. Deben
guardarse en un archivo local excluido de Git o en otro mecanismo de
configuración apropiado.

## 13. Configuración y persistencia

En una primera versión, los valores de calibración y umbrales pueden
estar en `config.h`. Más adelante se pueden guardar parámetros editables
en memoria no volátil (Preferences/NVS).

Si se persisten parámetros, validar sus rangos al cargarlos. Nunca
persistir como estado de arranque una orden de bomba encendida. Después
de un reinicio, el sistema debe arrancar con la bomba apagada.

## 14. Plan de desarrollo por etapas

### Etapa 1: Preparar el entorno

-   Crear el proyecto PlatformIO.
-   Confirmar la definición de placa ESP32-S3.
-   Compilar y cargar un programa mínimo.
-   Verificar el monitor serie.

### Etapa 2: Comprobar I2C

-   Conectar la OLED y el SHT31 con alimentación y niveles lógicos
    compatibles.
-   Ejecutar un escáner I2C.
-   Registrar las direcciones detectadas.
-   Probar la pantalla por separado.
-   Leer temperatura y humedad del SHT31.

### Etapa 3: Comprobar humedad del suelo

-   Conectar el sensor capacitivo a un ADC adecuado.
-   Mostrar la lectura RAW por el monitor serie.
-   Medir valores en condiciones de sustrato seco y húmedo.
-   Definir y probar la conversión a porcentaje.

### Etapa 4: Integrar la pantalla

-   Mostrar las mediciones.
-   Mostrar el modo y el estado de la bomba.
-   Mostrar errores de sensores.

### Etapa 5: Probar el relé y la bomba

-   Identificar alimentación, polaridad de activación y compatibilidad
    lógica del módulo.
-   Probar el relé sin conectar la bomba.
-   Comprobar el estado apagado al arrancar.
-   Integrar la bomba con una fuente externa de baja tensión DC
    adecuada.
-   Probar apagado manual y límite máximo de funcionamiento.

### Etapa 6: Implementar la lógica automática

-   Agregar umbrales e histéresis.
-   Agregar tiempo máximo y tiempo de espera.
-   Simular diferentes lecturas.
-   Comprobar que las fallas de sensores dejan la bomba apagada.

### Etapa 7: Crear la interfaz web

-   Crear la red AP.
-   Publicar el panel.
-   Mostrar datos actualizados.
-   Agregar controles y validación de parámetros.
-   Verificar que el servidor siga respondiendo mientras se ejecuta la
    lógica de riego.

### Etapa 8: Pruebas completas

-   Probar con el sensor instalado en el sustrato real.
-   Observar la respuesta del suelo después de regar.
-   Ajustar los umbrales.
-   Comprobar fugas, salpicaduras y estabilidad de alimentación.
-   Documentar resultados y limitaciones.

## 15. Pruebas de aceptación

El proyecto se considerará funcional cuando:

-   La ESP32-S3 arranque y mantenga la bomba apagada.
-   La pantalla OLED muestre información correctamente.
-   El SHT31 entregue temperatura y humedad ambiental válidas.
-   El sensor capacitivo produzca lecturas estables y calibradas para el
    sustrato utilizado.
-   El modo automático active el riego cuando corresponda y lo detenga
    al alcanzar el umbral de parada.
-   El tiempo máximo de bomba se respete incluso si el navegador se
    desconecta.
-   Los errores de sensores impidan el riego automático.
-   La interfaz web permita consultar el estado y controlar las
    funciones autorizadas.
-   El sistema no se bloquee durante las lecturas, actualizaciones de
    pantalla o solicitudes web.

## 16. Configuración física verificada en el montaje real

1.  **Placa confirmada:** `ESP32-S3-N16R8` (doble puerto USB-C; usar el puerto **UART derecho** para monitor serie).
2.  **Pines GPIO fijados en `include/pins.h`:** `PIN_I2C_SDA = 17`, `PIN_I2C_SCL = 18`, `PIN_SOIL_ADC = 4` (`ADC1`), `PIN_RELAY = 5`.
3.  **Bus I2C:** OLED SSD1306 confirmada en `0x3C`; SHT31 autodetectado (`0x44`/`0x45`).
4.  **Sensor capacitivo:** validado a `3.3 V` con calibración real en tierra (`SOIL_DRY_RAW = 3250`, `SOIL_WET_RAW = 1220`).
5.  **Etapa de potencia y relé (`HW-307`):** el módulo resultó activo en `LOW` a `5 V`, por lo que se integró un **driver NPN (`2N2222A 331`) + resistencia `1 kΩ`** (`RELAY_ACTIVE_LEVEL = HIGH`) alimentado desde fuente externa `5 V / 2 A`, más **diodo flyback `RL207`** en paralelo con la minibomba `2100198`.
6.  **Tiempos de seguridad (`include/config.h`):** pulso automático inicial `8 s` (ajustable `1–30 s` en web), límite manual `20 s` y *cooldown* automático `30 s`.
7.  **Interfaz web:** Access Point `RiegoInteligente-AP` (clave `riego1234`) accesible en `http://192.168.4.1`.

## 17. Instrucciones para el asistente de programación (Antigravity)

Desarrolla el proyecto de forma incremental y modular usando PlatformIO
en Visual Studio Code y framework Arduino para ESP32.

Antes de escribir el firmware completo:

1.  Revisa la estructura propuesta y crea el proyecto.
2.  No inventes pines GPIO ni direcciones I2C. Déjalos centralizados
    como valores pendientes hasta confirmar el pinout y ejecutar el
    escáner I2C.
3.  No asumas la polaridad del relé. Implementa una configuración
    centralizada para `RELAY_ACTIVE_LEVEL` y mantenla pendiente de
    verificación.
4.  Implementa primero una prueba independiente de OLED, otra de SHT31 y
    otra del sensor capacitivo.
5.  Después integra el controlador de bomba con un estado inicial seguro
    (apagado).
6.  Implementa la lógica automática con histéresis, tiempo máximo de
    riego, tiempo de espera y detección de errores.
7.  Finalmente agrega la interfaz web local.
8.  Mantén el código no bloqueante, documentado y separado por módulos.
9.  Explica qué archivo se está creando y cómo probarlo. No cambies
    varias partes a la vez sin verificar que la etapa anterior funciona.
10. No agregues dependencias innecesarias ni credenciales reales al
    repositorio.
11. No conectes la bomba a un GPIO ni propongas alimentar la bomba desde
    la placa. Utiliza una fuente externa DC de baja tensión adecuada y
    conserva las protecciones descritas.
12. Antes de dar por terminada una etapa, proporciona los pasos para
    compilar, cargar y comprobar el resultado desde PlatformIO.

**Prioridad de implementación:** primero conseguir lecturas confiables
de los tres sensores/componentes de medición (sensor de suelo, SHT31 y
OLED); después controlar el relé y la bomba de forma segura; finalmente
integrar automatización e interfaz web.

------------------------------------------------------------------------

## 18. Nota de alcance

Este documento define la propuesta inicial de hardware y software. No
sustituye la verificación de las fichas técnicas ni las mediciones
eléctricas del montaje real. Los valores de calibración, pines,
direcciones I2C, fuente de alimentación y configuración del relé se
deben completar con pruebas sobre los componentes físicos antes de
operar el sistema de manera autónoma.
