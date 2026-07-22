/*
 * Author: Dayo
 * Date:   07/22/2026
 * File:   server.c
 *
 * Embedded-flash web server for the wall clock, built on odi_web_server.
 * Serves the clock pages and a JSON time endpoint.
 */

#include "server.h"

#include "odi_web_server.h"
#include "odi_web_server_espidf.h"

#include "esp_log.h"

#include <stdio.h>
#include <time.h>

static const char *TAG = "file_server";

static odi_web_transport_t *s_transport;
static odi_web_server_t    *s_server;

// handler to respond with the index page embedded in flash
static int index_html_get_handler(odi_web_request_t *req, void *ctx)
{
   (void)ctx;
   extern const unsigned char index_html_start[] asm(
       "_binary_index_html_start");
   extern const unsigned char index_html_end[] asm("_binary_index_html_end");
   const size_t index_html_size = (index_html_end - index_html_start);
   return odi_web_response_send_html(req, 200, (const char *)index_html_start,
                                      index_html_size);
}

// handler to respond with the about page embedded in flash
static int about_html_get_handler(odi_web_request_t *req, void *ctx)
{
   (void)ctx;
   extern const unsigned char about_html_start[] asm(
       "_binary_about_html_start");
   extern const unsigned char about_html_end[] asm("_binary_about_html_end");
   const size_t about_html_size = (about_html_end - about_html_start);
   return odi_web_response_send_html(req, 200, (const char *)about_html_start,
                                      about_html_size);
}

// handler to respond with the analog clock page embedded in flash
static int analog_html_get_handler(odi_web_request_t *req, void *ctx)
{
   (void)ctx;
   extern const unsigned char analog_html_start[] asm(
       "_binary_analog_html_start");
   extern const unsigned char analog_html_end[] asm("_binary_analog_html_end");
   const size_t analog_html_size = (analog_html_end - analog_html_start);
   return odi_web_response_send_html(req, 200, (const char *)analog_html_start,
                                      analog_html_size);
}

// handler to respond with the current time as JSON, so clients can
// display the device's SNTP-synced time instead of trusting their own
// clock
static int time_get_handler(odi_web_request_t *req, void *ctx)
{
   (void)ctx;
   time_t now = time(NULL);
   char   buf[32];
   snprintf(buf, sizeof(buf), "{\"epoch\":%lld}", (long long)now);
   return odi_web_response_send_json(req, 200, buf);
}

// start the clock web server
esp_err_t web_server_start(void)
{
   s_transport = odi_web_transport_espidf_create();
   if (!s_transport)
   {
      ESP_LOGE(TAG, "Failed to create web transport!");
      return ESP_FAIL;
   }

   const odi_web_server_config_t cfg = { .port = 80, .max_body_size = 0 };
   s_server                          = odi_web_server_create(&cfg, s_transport);
   if (!s_server)
   {
      ESP_LOGE(TAG, "Failed to create web server!");
      odi_web_transport_espidf_destroy(s_transport);
      s_transport = NULL;
      return ESP_FAIL;
   }

   odi_web_server_on(s_server, "/", ODI_WEB_GET, index_html_get_handler, NULL,
                     NULL);
   odi_web_server_on(s_server, "/about", ODI_WEB_GET, about_html_get_handler,
                     NULL, NULL);
   odi_web_server_on(s_server, "/analog", ODI_WEB_GET, analog_html_get_handler,
                     NULL, NULL);
   odi_web_server_on(s_server, "/api/time", ODI_WEB_GET, time_get_handler,
                     NULL, NULL);

   ESP_LOGI(TAG, "Starting HTTP Server on port: '%d'", cfg.port);
   if (odi_web_server_start(s_server) != 0)
   {
      ESP_LOGE(TAG, "Failed to start file server!");
      odi_web_server_destroy(s_server);
      odi_web_transport_espidf_destroy(s_transport);
      s_server    = NULL;
      s_transport = NULL;
      return ESP_FAIL;
   }

   return ESP_OK;
}
