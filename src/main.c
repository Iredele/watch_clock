/*
 * Author: Dayo
 * Date:   07/22/2026
 * File:   main.c
 *
 * Wi-Fi + SNTP wall clock. Connects to the network, syncs the clock,
 * and starts the embedded web server.
 */

#include "app_config.h"
#include "board.h"
#include "server.h"

#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "main";

static char strftime_buf[64];

// module table
// to add a module: implement init/update (subsystem wiring goes in
// subsystem/*_config.c, app-level features stay at src/ root), add one
// line here.
// clang-format off
static const app_module_t modules[] = {
   { "network",         net_module_init,       NULL },
};
// clang-format on
// system init
static bool system_init(void)
{
   for (int i = 0; i < (int)ARRAY_SIZE(modules); i++)
   {
      if (!modules[i].init())
      {
         ESP_LOGE(TAG, "%s init FAIL", modules[i].name);
         return false;
      }
   }
   return true;
}

int sntp_initialize(void);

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

   if (!board_init())
   {
      ESP_LOGE(TAG, "board init failed, halting");
      return;
   }

   if (!system_init())
   {
      ESP_LOGW(TAG, "system_init FAIL, running degraded");
   }

   ESP_LOGI(TAG, "waiting for network...");
   if (!net_module_wait_online(15000))
   {
      ESP_LOGW(TAG, "not online yet, continuing");
   }

   sntp_initialize();

   if (web_server_start() != ESP_OK)
   {
      ESP_LOGE(TAG, "web server FAILED to start");
   }

   while (1)
   {
      for (int i = 0; i < (int)ARRAY_SIZE(modules); i++)
      {
         if (modules[i].update)
         {
            modules[i].update();
         }
      }

      ESP_LOGI(TAG, "%s", ascii_time_now());
      vTaskDelay(pdMS_TO_TICKS(1000));
   }
}
