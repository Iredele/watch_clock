/*
 * Author: Dayo
 * Date:   07/14/2026
 * File:   app_config.h
 *
 * shared declarations for product wiring: the module init/update table
 * type used by main.c's superloop, session client ids shared across
 * wiring files, and accessors for each module's live instance.
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "connectivity.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// module type

typedef struct
{
   const char *name;
   bool        (*init)(void);
   void        (*update)(void); // NULL = task-driven, not polled
} app_module_t;

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif

// module declarations, one *_config.c per module

// brings up the network stack and odi_connectivity, and starts the task
// that drives conn_update(). Call once, before conn_is_online() or any
// other connectivity.h accessor is used.
bool net_module_init(void);

// blocks until conn_is_online() or timeout_ms elapses. Returns false on
// timeout — connectivity.h no longer offers this itself now that
// conn_update() is app-driven rather than task-driven.
bool net_module_wait_online(uint32_t timeout_ms);

#endif // APP_CONFIG_H