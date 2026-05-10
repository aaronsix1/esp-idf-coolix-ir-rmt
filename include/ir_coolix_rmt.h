#ifndef IR_COOLIX_RMT_H
#define IR_COOLIX_RMT_H

#include "driver/rmt_tx.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the RMT channel for Coolix IR transmission
 * 
 * @param gpio_num GPIO number to use for IR LED
 * @param out_chan Pointer to store the created RMT channel handle
 * @return esp_err_t ESP_OK on success
 */
esp_err_t ir_coolix_rmt_init(int gpio_num, rmt_channel_handle_t *out_chan);

/**
 * @brief Send a 24-bit Coolix IR code
 * 
 * @param chan RMT channel handle (created with ir_coolix_rmt_init)
 * @param code 24-bit code to send (e.g., 0xB25F40)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t ir_coolix_rmt_send(rmt_channel_handle_t chan, uint32_t code);

#ifdef __cplusplus
}
#endif

#endif // IR_COOLIX_RMT_H
