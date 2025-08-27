
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include <stdio.h>
#include "esp_err.h"
//#include "gama_nimble_prph.h"
#include "gama_nimble_prph_gatt_rollerShade.h"

esp_err_t ret = ESP_OK;
void app_main(void)
{
    ret = gama_nimble_prph_rollerShade_init();
}
