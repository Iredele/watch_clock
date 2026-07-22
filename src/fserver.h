/*
 * Author: Dayo
 * Date:   07/22/2026
 * File:   fserver.h
 *
 * Interface for starting the embedded-flash web server.
 */

#ifndef FSERVER_H
#define FSERVER_H

#include "esp_err.h"

esp_err_t file_server_start(void);

#endif // FSERVER_H