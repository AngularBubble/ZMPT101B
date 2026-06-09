#include <stdio.h>
#include "zmpt101b.h"

#define STACK_SIZE 2048

zmpt101b_handle_t zmpt101b;

static const char *TAG = "INFO";
void vReadValues( void * pvParameters );

void app_main(void)
{
    TaskHandle_t xHandle = NULL;

    adc_continuous_handle_t adc_handle = NULL; 

    zmpt101b_config_t config ={
        .zmp_adc_unit = ADC_UNIT_1,
        .zmp_adc_handle = adc_handle,
        .zmp_adc_channel = ADC_CHANNEL_6,   //GPIO_34
    };

    ESP_ERROR_CHECK(zmpt101b_init(&zmpt101b, &config));

    xTaskCreatePinnedToCore(vReadValues, "vReadValues", STACK_SIZE, ( void * ) 1, 2, &xHandle, 0);
}

void vReadValues( void * pvParameters ){
    esp_err_t err = ESP_OK;
    while(1){
        err = zmpt101b_read(&zmpt101b);
        if(err != ESP_OK){
            ESP_LOGE(TAG,"Failed to read zmpt101b: %s", esp_err_to_name(err));
        }
        for(int i = 0;i<256;i++){
            ESP_LOGI(TAG,"Valor lido[%i]: %lu", i, (unsigned long)zmpt101b.adc_data[i].raw_data);
        }
        
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        }
}