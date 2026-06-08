#ifndef ZMPT101B_H
#define ZMPT101B_H

 /** 
 * @file displayTFT.h
 * @brief Header file for ZMPT101B control functions.
 * @author Gustavo Henrique Lima de Araújo
 * @copyright 2026 ELE0629 - Tópicos Especiais em Sistemas Embarcados
 * @date 2026-06-05
 **/

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"

#if __cplusplus
extern "C"
{
#endif

typedef struct{
    adc_unit_t zmp_adc_unit;
    adc_oneshot_unit_handle_t zmp_adc_handle;
    adc_channel_t zmp_adc_channel;
    adc_cali_handle_t zmp_adc_cali_handle;
}zmpt101b_config_t;

typedef struct{
    zmpt101b_config_t config;
    SemaphoreHandle_t mutex;
}zmpt101b_handle_t;


/** @brief Initialize a ZMPT101B.
 * @param zmpt101b Pointer to the display handle.
 * @param config Pointer to the display configuration.
 * @return ESP_OK if successful, otherwise an error code.
**/
esp_err_t zmpt101b_init(
    zmpt101b_handle_t *zmpt101b,
    const zmpt101b_config_t *config);

/** @brief Initialize a ZMPT101B.
 * @param zmpt101b Pointer to the display handle.
 * @return Float value above 0 if successful, otherwise -1 for error.
**/
int zmpt101b_read(
    zmpt101b_handle_t *zmpt101b);

/** @brief Initialize a ZMPT101B.
 * @param zmpt101b Pointer to the display handle.
 * @return ESP_OK if successful, otherwise an error code.
**/
esp_err_t zmpt101b_deinit(
    zmpt101b_handle_t *zmpt101b);

#if __cplusplus
}
#endif

#endif //ZMPT101B_H