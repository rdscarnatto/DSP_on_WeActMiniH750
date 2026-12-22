#include "app_main.h"
#include "pcm5102.h"
#include "ladder.h"
#include <cmath>

extern I2S_HandleTypeDef hi2s2; // Definido por CubeMX en i2s.c
extern RNG_HandleTypeDef hrng; // Para generacion de numeros aleatorios

static daisysp::LadderFilter filtro;

// Variables para el oscilador y el LFO de prueba
static constexpr float SAMPLE_RATE = 48000.0f;
static float osc_phase = 0.0f;
static float lfo_phase = 0.0f;

void AudioEngineCallback(float* out_l, float* out_r, size_t size) {
    // Frecuencia base de la nota: 110 Hz (La2)
    const float osc_inc = 110.0f / SAMPLE_RATE;
    // Frecuencia del barrido del filtro: 0.5 Hz (un ciclo cada 2 segundos)
    const float lfo_inc = 0.5f / SAMPLE_RATE;

    for (size_t i = 0; i < size; ++i) {
        // 1. Generar onda diente de sierra (-1.0 a 1.0)
        float saw = (2.0f * osc_phase) - 1.0f;
        osc_phase += osc_inc;
        if (osc_phase >= 1.0f) {
            osc_phase -= 1.0f;
        }

        // 2. Modular la frecuencia de corte del filtro con un LFO
        float lfo = 0.5f * (1.0f + sinf(lfo_phase * 6.2831853f)); // 0.0 a 1.0
        lfo_phase += lfo_inc;
        if (lfo_phase >= 1.0f) {
            lfo_phase -= 1.0f;
        }

        // Barrer el corte entre 200 Hz y 3200 Hz
        filtro.SetFreq(200.0f + (lfo * 3000.0f));

        // 3. Procesar muestra a través del LadderFilter (con volumen al 30% por seguridad)
        float out = filtro.Process(saw * 0.3f);

        out_l[i] = out;
        out_r[i] = out;
    }
}

void app_init(void) {
    // Inicializar el filtro de DaisySP
    filtro.Init(SAMPLE_RATE);
    filtro.SetFreq(1000.0f);
    filtro.SetRes(0.75f); // Resonancia alta para notar bien el barrido

    // Arrancar el DAC PCM5102 por DMA
    audio_dac.Init(&hi2s2, AudioEngineCallback);
    audio_dac.Start();
}

void app_loop(void) {
    // El audio corre íntegramente por interrupción DMA; puedes parpadear un LED aquí
    uint32_t rng = 0;
    HAL_RNG_GenerateRandomNumber(&hrng, &rng);
    HAL_GPIO_TogglePin(PE3_GPIO_Port, PE3_Pin);
    HAL_Delay(rng % 600);
}
