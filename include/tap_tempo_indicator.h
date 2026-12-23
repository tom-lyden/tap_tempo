//
// Created by tomly on 23/12/2026.
//

#ifndef TAP_TEMPO_TAP_TEMPO_INDICATOR_H
#define TAP_TEMPO_TAP_TEMPO_INDICATOR_H

typedef enum
{
	TAP_TEMPO_INDICATOR_STATE_LOW  = 0,
	TAP_TEMPO_INDICATOR_STATE_HIGH = 1,
} tap_tempo_indicator_state_t;

void TapTempo_IndicatorInit(void);
void TapTempo_IndicatorSet(tap_tempo_indicator_state_t state);

#endif // TAP_TEMPO_TAP_TEMPO_INDICATOR_H
