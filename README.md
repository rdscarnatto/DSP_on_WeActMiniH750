# STM32H750 + DaisySP Audio Engine (PCM5102 I2S DMA)

Base de desarrollo en **C++17** para procesamiento digital de audio (DSP) en tiempo real sobre la placa **WeAct Studio MiniSTM32H750** (`STM32H750VBT6`), utilizando módulos portados de **DaisySP / Soundpipe** y salida de audio estéreo mediante un DAC **GY-PCM5102**.

---

## Arquitectura del Proyecto

El proyecto separa la configuración generada por STM32CubeMX (en C) de la lógica de síntesis y procesamiento de audio (en C++17) mediante un puente `extern "C"`, permitiendo regenerar periféricos sin perder código:

```text
├── Core/                  # Código base y periféricos HAL generados por STM32CubeMX (C)
├── Drivers/               # CMSIS y STM32H7xx HAL Drivers
├── App/
│   ├── Inc/
│   │   ├── app_main.h     # Puente C <-> C++
│   │   ├── pcm5102.h      # Driver I2S + DMA Double Buffer
│   │   └── ladder.h       # Filtro Moog Ladder (DaisySP / Soundpipe)
│   └── Src/
│       ├── app_main.cpp   # Motor de audio y bucle principal
│       ├── pcm5102.cpp    # Implementación DMA y gestión de caché
│       └── ladder.cpp     # Implementación DSP
├── CMakeLists.txt         # Configuración de compilación C11 / C++17 (arm-none-eabi)
└── STM32H750xx_FLASH.ld   # Linker script con sección .ram_d2 para DMA
```

---

## Hardware y Conexiones (GY-PCM5102)

### 1. Mapa de Pines (`I2S2` Half-Duplex Master)

| Pin PCM5102 | Pin STM32H750 | Función | Notas |
| :--- | :--- | :--- | :--- |
| **`VIN`** | **`+5V` (`VBUS`)** | Alimentación | Alimenta los reguladores LDO internos (DVDD/AVDD a 3.3V) |
| **`GND`** | **`GND`** | Tierra | Referencia común |
| **`LCK`** | **`PB12`** | `I2S2_WS` | Word Select / LRCLK (48 kHz) |
| **`BCK`** | **`PB10`** | `I2S2_CK` | Bit Clock |
| **`DIN`** | **`PC1`** | `I2S2_SDO` | Serial Data Out (16-bit Philips) |
| **`SCK`** | *Puente `H3L` a `L`* | System Clock | Usa PLL interno del PCM5102A (no requiere MCK externo) |

### 2. Configuración de Puentes Traseros (`H1L` – `H4L`)

En los módulos GY-PCM5102 con pads sin soldar, los pines de control quedan flotando. Es obligatorio soldar los jumpers de la cara posterior de la siguiente manera:

| Jumper | Pin del Chip | Puente Soldado | Función |
| :--- | :--- | :--- | :--- |
| **`H1L`** | `FLT` | Centro → **`L`** (GND) | Filtro digital de latencia normal |
| **`H2L`** | `DEMP` | Centro → **`L`** (GND) | De-emphasis desactivado |
| **`H3L`** | `SCK` | Centro → **`L`** (GND) | Habilita generación interna de reloj vía PLL |
| **`H4L`** | `XSMT` | Centro → **`H`** (3.3V) | Desactiva el *Soft Mute* permanente |

---

## Arquitectura de Audio y Memoria (`RAM_D2` + DMA)

### Flujo de Datos en Tiempo Real
* **Frecuencia de muestreo:** `48 kHz` | **Formato:** `16-bit` estéreo intercalado (`[L, R, L, R...]`).
* **Double Buffering (Ping-Pong):** El controlador `DMA1 Stream 0` opera en modo **Circular** sobre un buffer de 256 frames estéreo (dividido en dos mitades de `128` muestras por canal).
* **Interrupciones:**
  1. `HAL_I2S_TxHalfCpltCallback`: Mientras el DMA transmite la segunda mitad del buffer, el CPU calcula el siguiente bloque de 128 muestras en punto flotante (`-1.0f` a `1.0f`) y lo escribe en la primera mitad.
  2. `HAL_I2S_TxCpltCallback`: Invierte los roles al completarse la transmisión total.

### Gestión de Memoria y Caché en STM32H7
En la arquitectura del STM32H750, el controlador `DMA1` **no tiene acceso físico a la memoria `DTCMRAM`** (donde el enlazador ubica por defecto las variables globales y estáticas). Para evitar silencio o fallos de bus:

1. **Ubicación explícita en `RAM_D2`:** El buffer DMA se declara con el atributo `__attribute__((section(".ram_d2")))`, mapeado en el *linker script* (`STM32H750xx_FLASH.ld`) dentro de la región `RAM_D2` (accesible por la matriz de buses AHB/DMA).
2. **Coherencia de D-Cache:** El buffer está alineado a 32 bytes (`__attribute__((aligned(32)))`) y tras cada escritura del CPU se ejecuta `SCB_CleanDCache_by_Addr()` para volcar los datos desde la caché L1 hacia la SRAM antes de que el DMA los lea.

---

## Compilación y Entorno

* **IDE:** Visual Studio Code con extensión **STM32 VS Code Extension** / **CMake Tools**.
* **Toolchain:** `arm-none-eabi-gcc / g++` (C++17 con `-fno-exceptions -fno-rtti` y unidad FPU hardware `-mfpu=fpv5-d16 -mfloat-abi=hard`).
* **Nota CMake:** Al añadir nuevos archivos `.cpp` dentro de `App/Src/`, ejecutar **`CMake: Configure`** en VS Code para actualizar `file(GLOB_RECURSE)`.

---

## Créditos y Licencias

* **DaisySP / Soundpipe:** Algoritmos DSP portados a C++ por Ben Sergentanis / Electrosmith (Licencia MIT), basados en *Soundpipe* de Paul Batchelor.
* **Hardware Base:** Esquema derivado de [WeActStudio/MiniSTM32H7xx](https://github.com).


