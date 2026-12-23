//
// Created by tomly on 23/12/2026.
//

#ifndef TAP_TEMPO_TAP_TEMPO_INDICATOR_H
#define TAP_TEMPO_TAP_TEMPO_INDICATOR_H

#include <stdbool.h>
#include <stdint.h>
#include <timer.h>

typedef enum
{
	TAP_TEMPO_INDICATOR_STATE_LOW  = 0,
	TAP_TEMPO_INDICATOR_STATE_HIGH = 1,
} tap_tempo_indicator_state_t;

typedef struct
{
	uint8_t duty_cycle_percentage;
	uint32_t tick_frequency_hz;
	get_ticks_t* get_ticks;
} tap_tempo_indicator_cfg_t;

typedef struct
{
	bool period_phase;
	timer_t phase_timer;
	
	uint32_t tick_frequency_hz;
	
	uint8_t duty_cycle_percentage;
	uint32_t high_duration_ticks;
	uint32_t low_duration_ticks;
	uint32_t tick_remainder;
	uint32_t remainder_accumulator;
	uint32_t remainder_denominator;
} tap_tempo_indicator_t;

void TapTempo_IndicatorInit(tap_tempo_indicator_t* indicator, tap_tempo_indicator_cfg_t* cfg);
void TapTempo_IndicatorSet(tap_tempo_indicator_t* indicator, uint32_t tempo);
void TapTempo_IndicatorUpdate(tap_tempo_indicator_t* indicator);

#endif // TAP_TEMPO_TAP_TEMPO_INDICATOR_H
