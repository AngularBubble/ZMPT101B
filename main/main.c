#include <stdio.h>
#include "zmpt101b.h"

#define STACK_SIZE 2048

zmpt101b_handle_t zmpt101b;

static const char *TAG = "INFO";
void vReadValues( void * pvParameters );

void app_main(void)
{
    TaskHandle_t xHandle = NULL;

    adc_oneshot_unit_handle_t adc_handle = NULL; 
    adc_cali_handle_t adc_cali_handle = NULL;  

    zmpt101b_config_t config ={
        .zmp_adc_unit = ADC_UNIT_1,
        .zmp_adc_handle = adc_handle,
        .zmp_adc_channel = ADC_CHANNEL_6,   //GPIO_34
        .zmp_adc_cali_handle = adc_cali_handle
    };

    ESP_ERROR_CHECK(zmpt101b_init(&zmpt101b, &config));

    xTaskCreatePinnedToCore(vReadValues, "vReadValues", STACK_SIZE, ( void * ) 1, 2, &xHandle, 0);
}

void vReadValues( void * pvParameters ){
    float value;
    while(1){
        value = zmpt101b_read(&zmpt101b);

        ESP_LOGI(TAG,"Valor lido: %f", value);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        }
}