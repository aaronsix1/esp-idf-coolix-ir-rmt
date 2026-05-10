#include "ir_coolix_rmt.h"
#include "esp_log.h"
#include "driver/rmt_tx.h"

static const char *TAG = "COOLIX_RMT";

// Protocol constants
#define COOLIX_HDR_MARK    4900
#define COOLIX_HDR_SPACE   4400
#define COOLIX_BIT_MARK    540
#define COOLIX_ONE_SPACE   1620
#define COOLIX_ZERO_SPACE  540
#define COOLIX_RESOLUTION_HZ 1000000 // 1MHz = 1us resolution

static rmt_encoder_handle_t copy_encoder = NULL;

esp_err_t ir_coolix_rmt_init(int gpio_num, rmt_channel_handle_t *out_chan) {
    rmt_tx_channel_config_t tx_chan_config = {
        .gpio_num = (gpio_num_t)gpio_num,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = COOLIX_RESOLUTION_HZ,
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
    };
    
    rmt_carrier_config_t carrier_cfg = {
        .frequency_hz = 38000,
        .duty_cycle = 0.33,
    };

    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_chan_config, out_chan));
    ESP_ERROR_CHECK(rmt_apply_carrier(*out_chan, &carrier_cfg));
    ESP_ERROR_CHECK(rmt_enable(*out_chan));

    rmt_copy_encoder_config_t copy_encoder_config = {};
    return rmt_new_copy_encoder(&copy_encoder_config, &copy_encoder);
}

esp_err_t ir_coolix_rmt_send(rmt_channel_handle_t chan, uint32_t code) {
    rmt_symbol_word_t symbols[100]; 
    int s = 0;

    // Header
    symbols[s++] = (rmt_symbol_word_t){ .duration0 = COOLIX_HDR_MARK, .level0 = 1, .duration1 = COOLIX_HDR_SPACE, .level1 = 0 };

    // Data: 3 bytes (24 bits) + their inverse
    for (int i = 16; i >= 0; i -= 8) {
        uint8_t byte_val = (code >> i) & 0xFF;
        
        // Normal Byte
        for (int b = 7; b >= 0; b--) {
            uint32_t bit = (byte_val >> b) & 1;
            uint32_t space = bit ? COOLIX_ONE_SPACE : COOLIX_ZERO_SPACE;
            symbols[s++] = (rmt_symbol_word_t){ .duration0 = COOLIX_BIT_MARK, .level0 = 1, .duration1 = (uint16_t)space, .level1 = 0 };
        }
        
        // Inverted Byte
        uint8_t inv_val = byte_val ^ 0xFF;
        for (int b = 7; b >= 0; b--) {
            uint32_t bit = (inv_val >> b) & 1;
            uint32_t space = bit ? COOLIX_ONE_SPACE : COOLIX_ZERO_SPACE;
            symbols[s++] = (rmt_symbol_word_t){ .duration0 = COOLIX_BIT_MARK, .level0 = 1, .duration1 = (uint16_t)space, .level1 = 0 };
        }
    }

    // End pulse
    symbols[s++] = (rmt_symbol_word_t){ .duration0 = COOLIX_BIT_MARK, .level0 = 1, .duration1 = 0, .level1 = 0 };

    // Transmit with 3 repeats total (original + 2)
    rmt_transmit_config_t transmit_config = { .loop_count = 2 };
    esp_err_t err = rmt_transmit(chan, copy_encoder, symbols, s * sizeof(rmt_symbol_word_t), &transmit_config);
    if (err == ESP_OK) {
        rmt_tx_wait_all_done(chan, -1);
    }
    
    return err;
}
