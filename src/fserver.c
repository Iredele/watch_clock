/*
 * Author: Dayo
 * Date:   07/22/2026
 * File:   fserver.c
 *
 * Embedded-flash web server for the wall clock. Serves the clock pages
 * and a JSON time endpoint.
 */

#include "esp_err.h"
#include "esp_log.h"

#include "esp_http_server.h"

#include <stdio.h>
#include <time.h>

static const char *TAG = "file_server";

// handler to respond with the index page embedded in flash
static esp_err_t index_html_get_handler(httpd_req_t *req)
{
   extern const unsigned char index_html_start[] asm(
       "_binary_index_html_start");
   extern const unsigned char index_html_end[] asm("_binary_index_html_end");
   const size_t index_html_size = (index_html_end - index_html_start);
   httpd_resp_set_type(req, "text/html");
   httpd_resp_send(req, (const char *)index_html_start, index_html_size);
   return ESP_OK;
}

// handler to respond with the about page embedded in flash
static esp_err_t about_html_get_handler(httpd_req_t *req)
{
   extern const unsigned char about_html_start[] asm(
       "_binary_about_html_start");
   extern const unsigned char about_html_end[] asm("_binary_about_html_end");
   const size_t about_html_size = (about_html_end - about_html_start);
   httpd_resp_set_type(req, "text/html");
   httpd_resp_send(req, (const char *)about_html_start, about_html_size);
   return ESP_OK;
}

// handler to respond with the analog clock page embedded in flash
static esp_err_t analog_html_get_handler(httpd_req_t *req)
{
   extern const unsigned char analog_html_start[] asm(
       "_binary_analog_html_start");
   extern const unsigned char analog_html_end[] asm("_binary_analog_html_end");
   const size_t analog_html_size = (analog_html_end - analog_html_start);
   httpd_resp_set_type(req, "text/html");
   httpd_resp_send(req, (const char *)analog_html_start, analog_html_size);
   return ESP_OK;
}

// handler to respond with the current time as JSON, so clients can
// display the device's SNTP-synced time instead of trusting their own
// clock
static esp_err_t time_get_handler(httpd_req_t *req)
{
   time_t now = time(NULL);
   char   buf[32];
   int    len = snprintf(buf, sizeof(buf), "{\"epoch\":%lld}", (long long)now);
   httpd_resp_set_type(req, "application/json");
   httpd_resp_send(req, buf, len);
   return ESP_OK;
}

// start the clock web server
esp_err_t file_server_start(void)
{
   httpd_handle_t server = NULL;
   httpd_config_t config = HTTPD_DEFAULT_CONFIG();

   ESP_LOGI(TAG, "Starting HTTP Server on port: '%d'", config.server_port);
   if (httpd_start(&server, &config) != ESP_OK)
   {
      ESP_LOGE(TAG, "Failed to start file server!");
      return ESP_FAIL;
   }

   httpd_uri_t index_uri
       = { .uri = "/", .method = HTTP_GET, .handler = index_html_get_handler };
   httpd_register_uri_handler(server, &index_uri);

   httpd_uri_t about_uri = { .uri     = "/about",
                             .method  = HTTP_GET,
                             .handler = about_html_get_handler };
   httpd_register_uri_handler(server, &about_uri);

   httpd_uri_t analog_uri = { .uri     = "/analog",
                              .method  = HTTP_GET,
                              .handler = analog_html_get_handler };
   httpd_register_uri_handler(server, &analog_uri);

   httpd_uri_t time_uri = { .uri     = "/api/time",
                            .method  = HTTP_GET,
                            .handler = time_get_handler };
   httpd_register_uri_handler(server, &time_uri);

   return ESP_OK;
}
