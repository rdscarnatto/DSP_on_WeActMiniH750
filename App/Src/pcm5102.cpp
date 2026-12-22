#include "pcm5102.h"
#include <algorithm>

// Ubicamos el buffer DMA en RAM_D2 para que el DMA1 tenga acceso físico
// y alineado a 32 bytes para coherencia de caché
__attribute__((section(".ram_d2"))) __attribute__((aligned(32)))
static int16_t dma_tx_buffer[DMA_BUFFER_LEN];

Pcm5102Driver audio_dac;

void Pcm5102Driver::Init(I2S_HandleTypeDef* hi2s, AudioCallback cb) {
    hi2s_ = hi2s;
    callback_ = cb;
    std::fill_n(dma_tx_buffer, DMA_BUFFER_LEN, 0);
}

void Pcm5102Driver::Start() {
    if (hi2s_) {
        HAL_I2S_Transmit_DMA(hi2s_, reinterpret_cast<uint16_t*>(dma_tx_buffer), DMA_BUFFER_LEN);
    }
}

void Pcm5102Driver::Stop() {
    if (hi2s_) {
        HAL_I2S_DMAStop(hi2s_);
    }
}

void Pcm5102Driver::OnHalfTransfer() {
    ProcessHalf(0); // Procesa la primera mitad mientras el DMA lee la segunda
}

void Pcm5102Driver::OnFullTransfer() {
    ProcessHalf(DMA_BUFFER_LEN / 2); // Procesa la segunda mitad
}

void Pcm5102Driver::ProcessHalf(size_t offset) {
    if (!callback_) return;

    // 1. Llamar al motor DSP (DaisySP) en punto flotante
    callback_(left_buf_, right_buf_, AUDIO_BLOCK_SIZE);

    // 2. Convertir de float [-1.0, 1.0] a int16_t intercalado [L, R, L, R...]
    for (size_t i = 0; i < AUDIO_BLOCK_SIZE; ++i) {
        float l = std::max(-1.0f, std::min(1.0f, left_buf_[i]));
        float r = std::max(-1.0f, std::min(1.0f, right_buf_[i]));

        dma_tx_buffer[offset + (i * 2)]     = static_cast<int16_t>(l * 32767.0f);
        dma_tx_buffer[offset + (i * 2) + 1] = static_cast<int16_t>(r * 32767.0f);
    }

    // 3. Limpiar Data Cache (D-Cache) para que el DMA lea los datos nuevos de RAM
    SCB_CleanDCache_by_Addr(reinterpret_cast<uint32_t*>(&dma_tx_buffer[offset]), 
                            (DMA_BUFFER_LEN / 2) * sizeof(int16_t));
}

// Puente con las interrupciones en C de la HAL de STM32
extern "C" {
    void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s) {
        audio_dac.OnHalfTransfer();
    }

    void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s) {
        audio_dac.OnFullTransfer();
    }
}
