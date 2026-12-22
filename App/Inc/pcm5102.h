#pragma once
#include "main.h"
#include <cstdint>
#include <cstddef>

// Tamaño del bloque en muestras estéreo (frames)
constexpr size_t AUDIO_BLOCK_SIZE = 128; 
// Buffer total: 2 mitades (ping-pong) * 2 canales (L/R)
constexpr size_t DMA_BUFFER_LEN = AUDIO_BLOCK_SIZE * 2 * 2;

class Pcm5102Driver {
public:
    // Tipo de función callback para procesar bloques en float (-1.0 a 1.0)
    using AudioCallback = void (*)(float* out_l, float* out_r, size_t size);

    void Init(I2S_HandleTypeDef* hi2s, AudioCallback cb);
    void Start();
    void Stop();

    // Llamadas desde las interrupciones C de la HAL
    void OnHalfTransfer();
    void OnFullTransfer();

private:
    void ProcessHalf(size_t offset);

    I2S_HandleTypeDef* hi2s_ = nullptr;
    AudioCallback callback_ = nullptr;
    float left_buf_[AUDIO_BLOCK_SIZE];
    float right_buf_[AUDIO_BLOCK_SIZE];
};

extern Pcm5102Driver audio_dac;
