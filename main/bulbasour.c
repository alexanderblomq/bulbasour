#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include <string.h>

#define LED_PIN GPIO_NUM_8
#define DT_PIN GPIO_NUM_0
#define CLK_PIN GPIO_NUM_1

void app_main(void) {
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    gpio_reset_pin(DT_PIN);
    gpio_reset_pin(CLK_PIN);
    gpio_set_direction(DT_PIN, GPIO_MODE_INPUT);
    gpio_set_direction(CLK_PIN, GPIO_MODE_INPUT);

    int lastClk = -1;
    gpio_set_level(GPIO_NUM_5, 1);

    int amount = 0;


    while (1) {

      int clk_level = gpio_get_level(CLK_PIN);
      if(clk_level != lastClk) {
        lastClk = clk_level;
        int dt_level = gpio_get_level(DT_PIN);

        if(clk_level == 0) {
          switch(dt_level) {
            case 0:
              amount++;
              break;
            case 1:
              amount--;
              break;
            default:
              break;
          }
        }
      }
      char amount_string[20];
      snprintf(amount_string, 20, "%d", amount);
      printf("Value: %s\n", amount_string); 
      vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}
