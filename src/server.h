/*
 * Author: Dayo
 * Date:   07/22/2026
 * File:   server.h
 *
 * Interface for starting the embedded-flash web server.
 */

#ifndef SERVER_H
#define SERVER_H

#include "esp_err.h"

esp_err_t web_server_start(void);

#endif // SERVER_H
