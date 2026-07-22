/*
 * Author: Dayo
 * Date:   07/22/2026
 * File:   main.c
 *
 * Wi-Fi + SNTP wall clock. Connects to the network, syncs the clock,
 * and starts the embedded web server.
 */

#include "fserver.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "main";

#define WIFI_CONNECTED_BIT BIT0

static esp_netif_t       *s_netif;
static char               ip_addr[32];
static EventGroupHandle_t s_wifi_event_group;
static char               strftime_buf[64];

int sntp_initialize(void);

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
   if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START)
   {
      esp_wifi_connect();
   }
   else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED)
   {
      esp_wifi_connect(); // keep trying to rejoin
   }
   else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP)
   {
      esp_netif_ip_info_t info;
      if (esp_netif_get_ip_info(s_netif, &info) != ESP_OK)
      {
         return;
      }

      snprintf(ip_addr, 32, IPSTR, IP2STR(&info.ip));
      xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
   }
}

int wifi_start(void)
{
   s_netif            = esp_netif_create_default_wifi_sta();
   s_wifi_event_group = xEventGroupCreate();

   wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
   ESP_ERROR_CHECK(esp_wifi_init(&init_cfg));

   ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                              on_event, NULL));
   ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                              on_event, NULL));

   wifi_config_t sta = { 0 };
   strlcpy((char *)sta.sta.ssid, "ssid", sizeof sta.sta.ssid);
   strlcpy((char *)sta.sta.password, "password", sizeof sta.sta.password);

   ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
   ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &sta));
   ESP_ERROR_CHECK(esp_wifi_start());

   ESP_LOGI(TAG, "started");

   return 0;
}

int sntp_initialize(void)
{
   // set timezone to Pacific Time (Los Angeles), with DST rules
   setenv("TZ", "PST8PDT,M3.2.0,M11.1.0", 1);
   tzset();

   esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
   esp_netif_sntp_init(&config);

   if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000)) != ESP_OK)
   {
      ESP_LOGE(TAG, "Failed to update system time within 10s timeout");
   }

   sntp_set_sync_interval(60 * 1000);

   return 0;
}

char *ascii_time_now(void)
{
   time_t    now;
   struct tm timeinfo;

   time(&now);

   localtime_r(&now, &timeinfo);
   strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);

   return strftime_buf;
}

void app_main(void)
{
   ESP_LOGI(TAG, "Hello, ESP-IDF!");
   esp_err_t err = nvs_flash_init();
   if (err == ESP_ERR_NVS_NO_FREE_PAGES
       || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
   {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ESP_ERROR_CHECK(nvs_flash_init());
   }

   ESP_ERROR_CHECK(esp_netif_init());
   ESP_ERROR_CHECK(esp_event_loop_create_default());

   wifi_start();

   ESP_LOGI(TAG, "waiting for IP address...");
   xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE,
                       portMAX_DELAY);
   ESP_LOGI(TAG, "visit http://%s", ip_addr);

   sntp_initialize();

   if (file_server_start() != ESP_OK)
   {
      ESP_LOGE(TAG, "web server FAILED to start");
   }

   while (1)
   {
      ESP_LOGI(TAG, "%s", ascii_time_now());
      vTaskDelay(pdMS_TO_TICKS(1000));
   }
}