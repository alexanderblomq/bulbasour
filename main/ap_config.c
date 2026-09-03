#include "ap_config.h"

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_mac.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "dhcpserver/dhcpserver.h"

#include "lwip/err.h"
#include "lwip/dns.h"
#include "lwip/lwip_napt.h"
#include "lwip/ip4_addr.h"
#include "lwip/sockets.h"

#define HOME_WIFI_SSID             "Nancy"
#define HOME_WIFI_PASS            "8oirf8sbiym6"

#define EXAMPLE_ESP_WIFI_SSID      "Bulbasour Hub"
#define EXAMPLE_ESP_WIFI_PASS      "local_password12!2"
#define EXAMPLE_MAX_STA_CONN       8

#define UPSTREAM_DNS_SERVER        "172.20.10.1"

static const char *TAG = "wifi_nat_bridge";
static esp_netif_t *s_ap_netif = NULL;
static esp_netif_t *s_sta_netif = NULL;

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*) event_data;
        ESP_LOGI(TAG, "Client joined: " MACSTR ", AID=%d", MAC2STR(event->mac), event->aid);
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*) event_data;
        ESP_LOGW(TAG, "Client left: " MACSTR ", reason=%d", MAC2STR(event->mac), event->reason);
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "Lost connection to home router. Retrying in 5 seconds...");
        vTaskDelay(pdMS_TO_TICKS(5000));
        esp_wifi_connect();
    } 
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "WAN IP: " IPSTR, IP2STR(&event->ip_info.ip));

        esp_netif_set_default_netif(s_sta_netif);
        ip_napt_enable(event->ip_info.ip.addr, 1);
        ESP_LOGI(TAG, "NAPT active on WAN interface.");
    }
}

void wifi_init_softap_sta(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    s_ap_netif = esp_netif_create_default_wifi_ap();
    s_sta_netif = esp_netif_create_default_wifi_sta();

    // 1. Configure SoftAP Subnet
    esp_netif_dhcps_stop(s_ap_netif);
    
    esp_netif_ip_info_t ip_info;
    memset(&ip_info, 0, sizeof(esp_netif_ip_info_t));
    esp_netif_str_to_ip4("192.168.100.1", &ip_info.ip);
    esp_netif_str_to_ip4("192.168.100.1", &ip_info.gw);
    esp_netif_str_to_ip4("255.255.255.0", &ip_info.netmask);
    ESP_ERROR_CHECK(esp_netif_set_ip_info(s_ap_netif, &ip_info));

    // 2. Point DHCP clients to look at the ESP32 itself (192.168.100.1) for DNS
    esp_netif_dns_info_t dns_info;
    memset(&dns_info, 0, sizeof(esp_netif_dns_info_t));
    dns_info.ip.type = IPADDR_TYPE_V4;
    dns_info.ip.u_addr.ip4.addr = ipaddr_addr("192.168.100.1");
    ESP_ERROR_CHECK(esp_netif_set_dns_info(s_ap_netif, ESP_NETIF_DNS_MAIN, &dns_info));

    dhcps_offer_t dhcps_dns_value = OFFER_DNS;
    ESP_ERROR_CHECK(esp_netif_dhcps_option(s_ap_netif, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER, &dhcps_dns_value, sizeof(dhcps_dns_value)));

    ESP_ERROR_CHECK(esp_netif_dhcps_start(s_ap_netif));

    // 3. Initialize NAPT Tables Explicitly
#if IP_NAPT
    ESP_LOGI(TAG, "SUCCESS: NAPT is enabled in the build!");
    ip_napt_enable(IP_NAPT_MAX, IP_PORTMAP_MAX);
#else
    ESP_LOGE(TAG, "FAILURE: IP_NAPT is not enabled in sdkconfig!");
#endif

    // 4. Wi-Fi Initialization
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_ap_config = {
        .ap = {
            .ssid = EXAMPLE_ESP_WIFI_SSID,
            .ssid_len = strlen(EXAMPLE_ESP_WIFI_SSID),
            .channel = 6,
            .password = EXAMPLE_ESP_WIFI_PASS,
            .max_connection = EXAMPLE_MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = false,
                .required = false,
            },
        },
    };

    wifi_config_t wifi_sta_config = {
        .sta = {
            .ssid = HOME_WIFI_SSID,
            .password = HOME_WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_ap_config));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_sta_config));

    ESP_ERROR_CHECK(esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW20));
    ESP_ERROR_CHECK(esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW20));

    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_max_tx_power(80);
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

    // 5. Start the DNS Proxy background task
    xTaskCreate(dns_proxy_task, "dns_proxy", 4096, NULL, 3, NULL);
}

void start_ap(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Starting Wi-Fi NAT Router");
    wifi_init_softap_sta();
}
