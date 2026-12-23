//
// Created by tomly on 17/09/2026.
//

#ifndef TAP_TEMPO_H
#define TAP_TEMPO_H

#include <stdint.h>
#include <timer.h>
#include <stdbool.h>
#include <tap_tempo_display.h>
#include <tap_tempo_input.h>

#define TAP_TEMPO_MIN_BPM (20)
#define TAP_TEMPO_MAX_BPM (240)
#define TAP_TEMPO_DEFAULT_BPM (120)

#define TAP_TEMPO_MIN_DUTY_CYCLE (1)
#define TAP_TEMPO_MAX_DUTY_CYCLE (99)
#define TAP_TEMPO_DEFAULT_DUTY_CYCLE (50)

typedef void tap_tempo_on_new_tempo_t(void* ctx, uint8_t new_tempo);

typedef struct
{
	get_ticks_t* get_ticks;
	uint32_t tick_frequency_hz;
	uint8_t duty_cycle_percentage;
	uint8_t initial_tempo;
} tap_tempo_cfg_t;

typedef struct
{
	uint8_t duty_cycle_percentage;
	uint32_t tick_frequency_hz;

	timer_t phase_timer;
	uint32_t current_tempo;
	uint32_t high_duration_ticks;
	uint32_t low_duration_ticks;
	uint32_t tick_remainder;
	uint32_t remainder_accumulator;
	bool period_phase;

	tap_tempo_display_t display;
	tap_tempo_input_t input;
} tap_tempo_t;

bool TapTempo_Init(tap_tempo_t* tap_tempo, const tap_tempo_cfg_t* cfg);
void TapTempo_Start(tap_tempo_t* tap_tempo);
void TapTempo_Update(tap_tempo_t* tap_tempo);

#endif // TAP_TEMPO_H
