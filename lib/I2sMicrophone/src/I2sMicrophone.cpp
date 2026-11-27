#include "I2sMicrophone.h"

#include "Fft.h"  // dsp::inmp441ToFloat

#if ESP_IDF_VERSION_MAJOR < 5
#include <driver/i2s.h>
static constexpr i2s_port_t kPort = I2S_NUM_0;
#endif

bool I2sMicrophone::begin(const I2sMicConfig& cfg) {
  if (started_) return true;

#if ESP_IDF_VERSION_MAJOR >= 5
  i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan.dma_desc_num = cfg.dmaBufCount;
  chan.dma_frame_num = cfg.dmaBufLen;
  if (i2s_new_channel(&chan, nullptr, &rx_) != ESP_OK) return false;

  i2s_std_config_t std = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(cfg.sampleRate),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
      .gpio_cfg = {.mclk = I2S_GPIO_UNUSED,
                   .bclk = static_cast<gpio_num_t>(cfg.pinSck),
                   .ws = static_cast<gpio_num_t>(cfg.pinWs),
                   .dout = I2S_GPIO_UNUSED,
                   .din = static_cast<gpio_num_t>(cfg.pinSd),
                   .invert_flags = {false, false, false}},
  };
  std.slot_cfg.slot_mask = cfg.rightChannel ? I2S_STD_SLOT_RIGHT : I2S_STD_SLOT_LEFT;
  if (i2s_channel_init_std_mode(rx_, &std) != ESP_OK || i2s_channel_enable(rx_) != ESP_OK) {
    i2s_del_channel(rx_);
    rx_ = nullptr;
    return false;
  }
#else
  i2s_config_t i2sCfg = {};
  i2sCfg.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
  i2sCfg.sample_rate = cfg.sampleRate;
  i2sCfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  i2sCfg.channel_format = cfg.rightChannel ? I2S_CHANNEL_FMT_ONLY_RIGHT : I2S_CHANNEL_FMT_ONLY_LEFT;
  i2sCfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  i2sCfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  i2sCfg.dma_buf_count = cfg.dmaBufCount;
  i2sCfg.dma_buf_len = cfg.dmaBufLen;
  i2sCfg.use_apll = false;

  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = cfg.pinSck;
  pins.ws_io_num = cfg.pinWs;
  pins.data_out_num = I2S_PIN_NO_CHANGE;
  pins.data_in_num = cfg.pinSd;

  if (i2s_driver_install(kPort, &i2sCfg, 0, nullptr) != ESP_OK) return false;
  if (i2s_set_pin(kPort, &pins) != ESP_OK) {
    i2s_driver_uninstall(kPort);
    return false;
  }
  i2s_zero_dma_buffer(kPort);
#endif
  started_ = true;
  return true;
}

void I2sMicrophone::end() {
  if (!started_) return;
#if ESP_IDF_VERSION_MAJOR >= 5
  i2s_channel_disable(rx_);
  i2s_del_channel(rx_);
  rx_ = nullptr;
#else
  i2s_driver_uninstall(kPort);
#endif
  started_ = false;
}

size_t I2sMicrophone::read(float* out, size_t count, uint32_t timeoutMs) {
  if (!started_) return 0;
  size_t written = 0;
  const uint32_t deadline = millis() + timeoutMs;
  while (written < count && static_cast<int32_t>(deadline - millis()) > 0) {
    size_t want = count - written;
    if (want > kChunk) want = kChunk;
    size_t bytes = 0;
#if ESP_IDF_VERSION_MAJOR >= 5
    i2s_channel_read(rx_, raw_, want * sizeof(int32_t), &bytes, pdMS_TO_TICKS(timeoutMs));
#else
    i2s_read(kPort, raw_, want * sizeof(int32_t), &bytes, pdMS_TO_TICKS(timeoutMs));
#endif
    const size_t got = bytes / sizeof(int32_t);
    for (size_t i = 0; i < got; ++i) out[written + i] = dsp::inmp441ToFloat(raw_[i]);
    written += got;
  }
  return written;
}
