/*
 * board.h — the application-facing board facet (odi_stack/docs/CONVENTIONS.md).
 *
 * This board has no peripherals beyond the on-chip WiFi radio, which
 * odi_connectivity's wifi backend drives directly (no board facet needed).
 * board_init() exists so main.c and other boards' main.c follow the same
 * bring-up shape; add facets here as real hardware is added.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>

// bring up clocks/buses and any on-board devices. Call once before any
// other board_* function. Returns true on success.
bool board_init(void);

#endif // BOARD_H
