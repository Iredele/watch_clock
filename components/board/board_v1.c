/*
 * board_v1.c — board support for the wall clock (no external chips).
 *
 * Nothing on this board beyond the ESP32 module itself and its on-chip
 * WiFi radio, so there is no schematic to transcribe and no chip driver
 * to bind. Copy this file to board_v2.c and edit if a respin adds
 * hardware; nothing above the board layer would change.
 */
#include "board.h"

bool board_init(void)
{
   return true;
}
