//
// Created by tomly on 17/09/2026.
//

#include <tap_tempo.h>
#include <math_utils.h>
#include <tap_tempo_display.h>
#include <tap_tempo_indicator.h>
#include <tap_tempo_input.h>

static void on_new_tempo(void* ctx, uint32_t tempo);
static void set_durations(tap_tempo_t* tap_tempo, uint32_t tempo);
static void start_phase(tap_tempo_t* tap_tempo);
static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint8_t tempo_bpm);
static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint8_t tempo_bpm);

bool TapTempo_Init(tap_tempo_t* tap_tempo, const tap_tempo_cfg_t* cfg)
{
	TapTempo_IndicatorInit();
	
	if (!TapTempo_DisplayInit(&tap_tempo->display))
		return false;
	
	uint32_t ticks_to_reset = tempo_to_period_ticks(cfg->tick_frequency_hz, TAP_TEMPO_MIN_BPM)
	+ tempo_to_period_ticks(cfg->tick_frequency_hz, TAP_TEMPO_MAX_BPM);
	
	tap_tempo_input_cfg_t tap_tempo_input_cfg = 
	{
		.get_ticks = cfg->get_ticks,
		.tick_frequency_hz = cfg->tick_frequency_hz,
		.ticks_to_reset = ticks_to_reset,
		.on_new_tempo = on_new_tempo,
		.on_new_tempo_arg = tap_tempo
	};
	
	if (!TapTempo_InputInit(&tap_tempo->input, &tap_tempo_input_cfg))
		return false;
	
	tap_tempo->duty_cycle_percentage = CLAMP(cfg->duty_cycle_percentage, TAP_TEMPO_MIN_DUTY_CYCLE, TAP_TEMPO_MAX_DUTY_CYCLE);
	tap_tempo->tick_frequency_hz = cfg->tick_frequency_hz;
	
	set_durations(tap_tempo, cfg->initial_tempo);

	Timer_Init(&tap_tempo->phase_timer, cfg->get_ticks);
	
	return true;
}

void TapTempo_Start(tap_tempo_t* tap_tempo)
{
	tap_tempo->period_phase = true;
	start_phase(tap_tempo);
}

void TapTempo_Update(tap_tempo_t* tap_tempo)
{
	TapTempo_InputUpdate(&tap_tempo->input);

	if (Timer_GetState(&tap_tempo->phase_timer) == TIMER_EXPIRED)
	{
		tap_tempo->period_phase = !tap_tempo->period_phase;

		start_phase(tap_tempo);
	}
	
	TapTempo_DisplayUpdate(&tap_tempo->display);
}

static void set_durations(tap_tempo_t* tap_tempo, uint32_t tempo)
{
	tap_tempo->current_tempo = CLAMP(tempo, TAP_TEMPO_MIN_BPM, TAP_TEMPO_MAX_BPM);
	uint32_t period_ticks = tempo_to_period_ticks(tap_tempo->tick_frequency_hz, tap_tempo->current_tempo);
	
	tap_tempo->tick_remainder = tempo_to_tick_remainder(tap_tempo->tick_frequency_hz, tap_tempo->current_tempo);
	tap_tempo->remainder_accumulator = 0U;
	tap_tempo->high_duration_ticks = PERCENTAGE(period_ticks, tap_tempo->duty_cycle_percentage);
	tap_tempo->low_duration_ticks = period_ticks - tap_tempo->high_duration_ticks;
	
	TapTempo_DisplaySet(&tap_tempo->display, tap_tempo->current_tempo);
}

static void on_new_tempo(void* ctx, uint32_t tempo)
{
	tap_tempo_t* tap_tempo = (tap_tempo_t*)ctx;
	set_durations(tap_tempo, tempo);

	tap_tempo->period_phase = true;
	start_phase(tap_tempo);
}

static void start_phase(tap_tempo_t* tap_tempo)
{
	TapTempo_IndicatorSet(tap_tempo->period_phase ? TAP_TEMPO_INDICATOR_STATE_HIGH : TAP_TEMPO_INDICATOR_STATE_LOW);

	uint32_t duration_ticks = tap_tempo->period_phase
		? tap_tempo->high_duration_ticks
		: tap_tempo->low_duration_ticks;
	
	if (tap_tempo->period_phase)
		tap_tempo->remainder_accumulator += tap_tempo->tick_remainder;
	
	if (tap_tempo->remainder_accumulator >= tap_tempo->current_tempo)
	{
		tap_tempo->remainder_accumulator -= tap_tempo->current_tempo;
		duration_ticks++;
	}

	Timer_Start(&tap_tempo->phase_timer, duration_ticks);
}

static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint8_t tempo_bpm)
{
	return MIN_TO_SEC * tick_freq_hz / tempo_bpm;
}

static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint8_t tempo_bpm)
{
	return (MIN_TO_SEC * tick_freq_hz) % tempo_bpm;
}
