//
// Created by tomly on 23/12/2026.
//

#ifndef TAP_TEMPO_TAP_TEMPO_INPUT_H
#define TAP_TEMPO_TAP_TEMPO_INPUT_H

#include <button.h>
#include <cqueue.h>
#include <stdbool.h>

#define TAP_TEMPO_INTERVAL_BUFFER_CAPACITY (2)
#define TAP_TEMPO_MIN_INTERVALS_FOR_TEMPO (2)

typedef void on_new_tempo_func_t(void*, uint32_t);

typedef struct
{
	get_ticks_t* get_ticks;
	uint32_t tick_frequency_hz;
	uint32_t ticks_to_reset;
	on_new_tempo_func_t* on_new_tempo;
	void* on_new_tempo_arg;
} tap_tempo_input_cfg_t;

typedef struct
{
	button_t button;
	
	get_ticks_t* get_ticks;
	uint32_t tick_frequency_hz;
	uint32_t reset_interval_ticks;
	
	timer_t input_reset_timer;
	
	uint32_t previous_tap_ticks;
	bool has_previous_tap;
	
	cqueue_t interval_queue;
	uint32_t interval_buffer[TAP_TEMPO_INTERVAL_BUFFER_CAPACITY];
	uint32_t interval_tick_sum;
	
	on_new_tempo_func_t* on_new_tempo;
	void* on_new_tempo_arg;
} tap_tempo_input_t;

bool TapTempo_InputInit(tap_tempo_input_t* input, tap_tempo_input_cfg_t* cfg);

void TapTempo_InputUpdate(tap_tempo_input_t* input);

#endif // TAP_TEMPO_TAP_TEMPO_INPUT_H
