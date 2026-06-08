#include <stdio.h>
#include "zmpt101b.h"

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
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = zmpt101b->config.zmp_adc_unit,
        .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    esp_err_t err = adc_oneshot_new_unit(&init_config, &zmpt101b->config.zmp_adc_handle);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to create adc onechot unit: %s", esp_err_to_name(err));
        vSemaphoreDelete(zmpt101b->mutex);
        return err;
    }

    adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    err = adc_oneshot_config_channel( zmpt101b->config.zmp_adc_handle, zmpt101b->config.zmp_adc_channel, &channel_config);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to config adc oneshot channel: %s", esp_err_to_name(err));
        vSemaphoreDelete(zmpt101b->mutex);
        return err;
    }

    // Configuração de inicialização de calibração ADC1
    adc_cali_line_fitting_config_t cali_config = {
        .unit_id = zmpt101b->config.zmp_adc_unit,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    err = adc_cali_create_scheme_line_fitting(&cali_config, &zmpt101b->config.zmp_adc_cali_handle);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to create cali scheme: %s", esp_err_to_name(err));
        vSemaphoreDelete(zmpt101b->mutex);
        return err;
    }

    return ESP_OK;
}

int zmpt101b_read(zmpt101b_handle_t *zmpt101b){
    static int zmp_raw;
    static int zmp_vol;

    if(xSemaphoreTake(zmpt101b->mutex, 1000/portTICK_PERIOD_MS) == pdTRUE){
        esp_err_t err = adc_oneshot_read(zmpt101b->config.zmp_adc_handle, zmpt101b->config.zmp_adc_channel, &zmp_raw);
        if(err != ESP_OK){
            ESP_LOGE(TAG, "Failed to read oneshot: %s", esp_err_to_name(err));
            xSemaphoreGive(zmpt101b->mutex);
            return -1;
        }

        err = adc_cali_raw_to_voltage(zmpt101b->config.zmp_adc_cali_handle, zmp_raw, &zmp_vol);
        if(err != ESP_OK){
            ESP_LOGE(TAG, "Failed to convert to voltage: %s", esp_err_to_name(err));
            xSemaphoreGive(zmpt101b->mutex);
            return -1;
        }

        xSemaphoreGive(zmpt101b->mutex);
    }

    return zmp_vol;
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

    esp_err_t err = adc_oneshot_del_unit(zmpt101b->config.zmp_adc_handle);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to delete oneshot unit: %s", esp_err_to_name(err));
        xSemaphoreGive(zmpt101b->mutex);
        return err;
    }

    err = adc_cali_delete_scheme_line_fitting(zmpt101b->config.zmp_adc_cali_handle);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to delete cali scheme: %s", esp_err_to_name(err));
        xSemaphoreGive(zmpt101b->mutex);
        return err;
    }

    xSemaphoreGive(zmpt101b->mutex);

    vSemaphoreDelete(zmpt101b->mutex);
    zmpt101b->mutex = NULL;
    
    ESP_LOGI(TAG, "zmpt101b deinitialized");

    return ESP_OK;
}