#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include <string.h>
#include <ap_config.h>
#include <cJSON.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "esp_log.h"
#include "esp_netif.h"

#define MULTICAST_IPV4_ADDR  "239.255.255.250"
#define MULTICAST_PORT       4001

static const char *TAG = "softap_multicast";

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

    start_ap();
}

void send_multicast(char *payload) {

}

void request_scan() {
//   cJSON *msg = NULL;
//   cJSON *cmd = NULL;
//   cJSON *data = NULL;
//   cJSON *accountTopic = NULL;
//
//   cJSON *scan_request = cJSON_CreateObject();
//   if(scan_request == NULL) goto end;
//   msg = cJSON_CreateObject();
//   if(msg == NULL) goto end;
//   cJSON_AddItemToObject(scan_request, "msg", msg);
//   cmd = cJSON_CreateString("scan");
// end:
}

void set_brightness(int brightness) {
  
}
//
//     while (1) {
//
//       int clk_level = gpio_get_level(CLK_PIN);
//       if(clk_level != lastClk) {
//         lastClk = clk_level;
//         int dt_level = gpio_get_level(DT_PIN);
//
//         if(clk_level == 0) {
//           switch(dt_level) {
//             case 0:
//               amount++;
//               break;
//             case 1:
//               amount--;
//               break;
//             default:
//               break;
//           }
//         }
//       }
//       char amount_string[20];
//       snprintf(amount_string, 20, "%d", amount);
//       printf("Value: %s\n", amount_string); 
//       vTaskDelay(5 / portTICK_PERIOD_MS);
//     }
// }
