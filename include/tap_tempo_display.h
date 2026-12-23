//
// Created by tomly on 23/12/2026.
//

#ifndef TAP_TEMPO_TAP_TEMPO_DISPLAY_H
#define TAP_TEMPO_TAP_TEMPO_DISPLAY_H

#include <ssd1306.h>
#include <stdbool.h>

typedef struct
{
	ssd1306_t ssd1306;
} tap_tempo_display_t;

bool TapTempo_DisplayInit(tap_tempo_display_t* display);
void TapTempo_DisplaySet(tap_tempo_display_t* display, uint8_t tempo);

void TapTempo_DisplayUpdate(tap_tempo_display_t* display);

#endif // TAP_TEMPO_TAP_TEMPO_DISPLAY_H
