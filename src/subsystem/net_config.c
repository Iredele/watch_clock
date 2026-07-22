/*
 * Author: Dayo
 * Date:   07/22/2026
 * File:   subsystem/net_config.c
 *
 * Product wiring for odi_connectivity (odi_stack's network manager).
 * This build carries WiFi only (the default CONN_TRANSPORTS); adding
 * ethernet or cellular is a build flag plus a board_net.h facet, not an
 * application change.
 *
 * conn_manager.c is pure C now — no vendor/RTOS includes, no task of its
 * own. This file supplies the platform hooks it needs (a clock, an HTTP
 * reachability probe), does the one-time network-stack bring-up
 * conn_init() no longer does, and drives conn_update() from a small
 * dedicated task.
 */

#include "app_config.h"

#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

static const char *TAG = "net_config";

#define WIFI_SSID           "203@Sofia_apartments"
#define WIFI_PASSWORD       "EDfFbwqJWVkF"
#define CONN_TASK_PERIOD_MS 200

static int64_t net_now_ms(void) { return esp_timer_get_time() / 1000; }

static bool net_probe(const char *url)
{
   esp_http_client_config_t cfg = {
      .url        = url,
      .method     = HTTP_METHOD_HEAD,
      .timeout_ms = 3000,
   };
   esp_http_client_handle_t http   = esp_http_client_init(&cfg);
   esp_err_t                err    = esp_http_client_perform(http);
   int                      status = esp_http_client_get_status_code(http);
   esp_http_client_cleanup(http);
   return err == ESP_OK && status > 0 && status < 500;
}

static void on_connect(conn_transport_id_t transport, void *ctx)
{
   (void)transport;
   (void)ctx;

   char ip[16];
   if (conn_get_ip(ip, sizeof ip))
   {
      ESP_LOGI(TAG, "visit http://%s", ip);
   }
}

static void on_disconnect(void *ctx)
{
   (void)ctx;
   ESP_LOGW(TAG, "network lost");
}

static void conn_task(void *arg)
{
   (void)arg;
   for (;;)
   {
      conn_update();
      vTaskDelay(pdMS_TO_TICKS(CONN_TASK_PERIOD_MS));
   }
}

bool net_module_init(void)
{
   esp_err_t err = nvs_flash_init();
   if (err == ESP_ERR_NVS_NO_FREE_PAGES
       || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
   {
      ESP_ERROR_CHECK(nvs_flash_erase());
      err = nvs_flash_init();
   }
   ESP_ERROR_CHECK(err);
   ESP_ERROR_CHECK(esp_netif_init());
   ESP_ERROR_CHECK(esp_event_loop_create_default());

   static const conn_config_t cfg = {
      .priority      = { CONN_TRANSPORT_WIFI },
      .wifi_ssid     = WIFI_SSID,
      .wifi_password = WIFI_PASSWORD,
      .now_ms        = net_now_ms,
      .probe         = net_probe,
   };

   conn_set_callbacks(&(conn_callbacks_t){
       .on_connect    = on_connect,
       .on_disconnect = on_disconnect,
   });

   if (conn_init(&cfg) != 0)
   {
      ESP_LOGE(TAG, "connectivity init failed: %s", conn_last_error());
      return false;
   }

   if (xTaskCreate(conn_task, "conn_update", 3072, NULL, 5, NULL) != pdPASS)
   {
      ESP_LOGE(TAG, "conn_update task create failed");
      return false;
   }

   return true;
}

bool net_module_wait_online(uint32_t timeout_ms)
{
   int64_t deadline = net_now_ms() + timeout_ms;
   while (!conn_is_online())
   {
      if (net_now_ms() >= deadline)
      {
         return false;
      }
      vTaskDelay(pdMS_TO_TICKS(50));
   }
   return true;
}
