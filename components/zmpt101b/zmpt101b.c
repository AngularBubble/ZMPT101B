#include <stdio.h>
#include "zmpt101b.h"


#define N 256 // Número de amostras do ADC
static const char *TAG = "ZMPT101B";

esp_err_t zmpt101b_init(zmpt101b_handle_t *zmpt101b, const zmpt101b_config_t *config){
    
    if (!zmpt101b || !config)
    {
        ESP_LOGE(TAG, "Invalid arguments");
        return ESP_ERR_INVALID_ARG;
    }

    zmpt101b->config = *config;

    zmpt101b->mutex = xSemaphoreCreateMutex();
    if (zmpt101b->mutex == NULL)
    {
        ESP_LOGE(TAG, "Failed to create mutex");
        return ESP_ERR_NO_MEM;
    }

    // Configuração de inicialização do ADC
    adc_continuous_handle_cfg_t init_config = 
    {
        .max_store_buf_size = (N*sizeof(adc_digi_output_data_t)),
        .conv_frame_size = (N*sizeof(adc_digi_output_data_t)),
    };
    esp_err_t err = adc_continuous_new_handle(&init_config, &zmpt101b->config.zmp_adc_handle);

    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to create adc continuous unit: %s", esp_err_to_name(err));
        vSemaphoreDelete(zmpt101b->mutex);
        return err;
    }

    //Configurando o adc continuo
    adc_continuous_config_t adc_continuous_cfg = {
        .sample_freq_hz = 20000,
        .conv_mode = ADC_CONV_SINGLE_UNIT_1, // Modo de conversão
        .format = ADC_DIGI_OUTPUT_FORMAT_TYPE1, // Formato de saída
        .adc_pattern = (adc_digi_pattern_config_t[])
        {
            {
                .atten = ADC_ATTEN_DB_12, // Atenuação de 12dB
                .channel = zmpt101b->config.zmp_adc_channel, // Canal do ADC
                .unit = zmpt101b->config.zmp_adc_unit, // Unidade do ADC
                .bit_width = ADC_BITWIDTH_12, // Resolução de 12 bits
            }
        },
        .pattern_num = 1, // Número de padrões
    };
    err = adc_continuous_config(zmpt101b->config.zmp_adc_handle, &adc_continuous_cfg);

    if (err != ESP_OK){
        ESP_LOGE(TAG, "Failed to configure adc continuous handler: %s", esp_err_to_name(err));
        adc_continuous_deinit(zmpt101b->config.zmp_adc_handle);
        return err;
    }

    //Iniciando o adc continuo
    err = adc_continuous_start(zmpt101b->config.zmp_adc_handle);
    if (err != ESP_OK)    {
        ESP_LOGE(TAG, "Failed to start adc continuous: %s", esp_err_to_name(err));
        vSemaphoreDelete(zmpt101b->mutex);
        adc_continuous_deinit(zmpt101b->config.zmp_adc_handle);
        return err;
    }

    return ESP_OK;
}

esp_err_t zmpt101b_read(zmpt101b_handle_t *zmpt101b){
    uint32_t num_samples = 0;
    uint32_t length_to_read = N * sizeof(adc_digi_output_data_t);
    uint8_t result[length_to_read];
    memset(result, 0xcc, length_to_read);
    uint32_t bytes_read = 0;

    if(xSemaphoreTake(zmpt101b->mutex, 1000/portTICK_PERIOD_MS) == pdTRUE){
        esp_err_t err = adc_continuous_read(zmpt101b->config.zmp_adc_handle, result, length_to_read, &bytes_read, 1000);
        if(err != ESP_OK){
            ESP_LOGE(TAG, "Failed to read adc continuous: %s", esp_err_to_name(err));
            xSemaphoreGive(zmpt101b->mutex);
            return err;
        }
        if (bytes_read == 0) 
        {
            xSemaphoreGive(zmpt101b->mutex);
            return ESP_ERR_TIMEOUT;
        }

        err = adc_continuous_parse_data(zmpt101b->config.zmp_adc_handle, result, bytes_read, (adc_continuous_data_t *)zmpt101b->adc_data, &num_samples);
        if(err != ESP_OK && err != ESP_ERR_INVALID_STATE){
            ESP_LOGE(TAG, "Failed to parse adc continuous data: %s", esp_err_to_name(err));
            xSemaphoreGive(zmpt101b->mutex);
            return err;
        }
        xSemaphoreGive(zmpt101b->mutex);
    }

    return ESP_OK;
}

esp_err_t zmpt101b_deinit(zmpt101b_handle_t *zmpt101b){
    if(!zmpt101b){
        ESP_LOGE(TAG, "Invalid arguments");
        return ESP_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(zmpt101b->mutex, portMAX_DELAY) != pdTRUE)
    {
        ESP_LOGW(TAG, "Failed to take mutex");
        return ESP_ERR_TIMEOUT;
    }

    esp_err_t err = adc_continuous_stop(zmpt101b->config.zmp_adc_handle);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to stop oneshot unit: %s", esp_err_to_name(err));
        xSemaphoreGive(zmpt101b->mutex);
        return err;
    }

    err = adc_continuous_deinit(zmpt101b->config.zmp_adc_handle);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to deinit adc: %s", esp_err_to_name(err));
        xSemaphoreGive(zmpt101b->mutex);
        return err;
    }

    xSemaphoreGive(zmpt101b->mutex);

    vSemaphoreDelete(zmpt101b->mutex);
    zmpt101b->mutex = NULL;
    
    ESP_LOGI(TAG, "zmpt101b deinitialized");

    return ESP_OK;
}