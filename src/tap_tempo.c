//
// Created by tomly on 17/09/2026.
//

#include <tap_tempo.h>
#include <math_utils.h>
#include <cqueue.h>
#include <stddef.h>

#define MIN_TO_SEC (60)

static void set_durations(tap_tempo_t* tap_tempo, uint32_t tempo);
static void start_indicator_phase(tap_tempo_t* tap_tempo);
static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint8_t tempo_bpm);
static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint8_t tempo_bpm);
static inline uint32_t period_ticks_to_tempo(uint32_t tick_freq_hz, uint32_t period_ticks);

void TapTempo_Init(tap_tempo_t* tap_tempo, const tap_tempo_cfg_t* cfg)
{
	tap_tempo->set_indicator = cfg->set_indicator;
	tap_tempo->get_ticks = cfg->get_ticks;
	tap_tempo->on_new_tempo = cfg->on_new_tempo;
	tap_tempo->on_new_tempo_ctx = cfg->on_new_tempo_ctx;

	tap_tempo->interval_tick_sum = 0;
	tap_tempo->previous_tap_ticks = 0;
	tap_tempo->has_previous_tap = false;

	CQueue_Init(&tap_tempo->interval_queue, tap_tempo->interval_buffer, TAP_TEMPO_INTERVAL_BUFFER_CAPACITY);

	tap_tempo->tick_frequency_hz = cfg->tick_frequency_hz;

	uint32_t min_period_ticks = tempo_to_period_ticks(tap_tempo->tick_frequency_hz, TAP_TEMPO_MAX_BPM);
	uint32_t max_period_ticks = tempo_to_period_ticks(tap_tempo->tick_frequency_hz, TAP_TEMPO_MIN_BPM);
	tap_tempo->reset_interval_ticks = min_period_ticks + max_period_ticks;
	
	tap_tempo->duty_cycle_percentage = CLAMP(cfg->duty_cycle_percentage, TAP_TEMPO_MIN_DUTY_CYCLE, TAP_TEMPO_MAX_DUTY_CYCLE);

	set_durations(tap_tempo, cfg->initial_tempo);

	Timer_Init(&tap_tempo->indicator_timer, cfg->get_ticks);
	Timer_Init(&tap_tempo->input_reset_timer, cfg->get_ticks);
}

void TapTempo_Start(tap_tempo_t* tap_tempo)
{
	tap_tempo->indicator_state = TAP_TEMPO_INDICATOR_STATE_HIGH;
	start_indicator_phase(tap_tempo);
}

void TapTempo_Update(tap_tempo_t* tap_tempo)
{
	if (Timer_GetState(&tap_tempo->input_reset_timer) == TIMER_EXPIRED)
	{
		tap_tempo->has_previous_tap = false;
		tap_tempo->previous_tap_ticks = 0;
		tap_tempo->interval_tick_sum = 0;
		CQueue_Clear(&tap_tempo->interval_queue);

		Timer_Stop(&tap_tempo->input_reset_timer);
	}

	if (Timer_GetState(&tap_tempo->indicator_timer) == TIMER_EXPIRED)
	{
		tap_tempo->indicator_state = tap_tempo->indicator_state == TAP_TEMPO_INDICATOR_STATE_HIGH
			? TAP_TEMPO_INDICATOR_STATE_LOW
			: TAP_TEMPO_INDICATOR_STATE_HIGH;

		start_indicator_phase(tap_tempo);
	}
}

void TapTempo_ButtonPress(void* ctx)
{
	tap_tempo_t* tap_tempo = (tap_tempo_t*)ctx;

	Timer_Stop(&tap_tempo->input_reset_timer);

	uint32_t current_ticks = tap_tempo->get_ticks();

	if (!tap_tempo->has_previous_tap)
	{
		tap_tempo->previous_tap_ticks = current_ticks;
		tap_tempo->has_previous_tap = true;
		return;
	}

	uint32_t new_interval = current_ticks - tap_tempo->previous_tap_ticks;
	tap_tempo->previous_tap_ticks = current_ticks;

	if (CQueue_IsFull(&tap_tempo->interval_queue))
	{
		uint32_t oldest_interval = 0;
		if (!CQueue_Pop(&tap_tempo->interval_queue, &oldest_interval))
			return;

		tap_tempo->interval_tick_sum -= oldest_interval;
	}

	if (!CQueue_Push(&tap_tempo->interval_queue, new_interval))
		return;

	tap_tempo->interval_tick_sum += new_interval;

	uint8_t num_intervals = CQueue_Count(&tap_tempo->interval_queue);
	if (num_intervals < TAP_TEMPO_MIN_INTERVALS_FOR_TEMPO)
		return;

	uint32_t period_ticks = tap_tempo->interval_tick_sum / num_intervals;
	uint32_t new_tempo = period_ticks_to_tempo(tap_tempo->tick_frequency_hz, period_ticks);
	set_durations(tap_tempo, new_tempo);

	tap_tempo->indicator_state = TAP_TEMPO_INDICATOR_STATE_HIGH;
	start_indicator_phase(tap_tempo);
}

void TapTempo_ButtonRelease(void* ctx)
{
	tap_tempo_t* tap_tempo = (tap_tempo_t*)ctx;

	Timer_Start(&tap_tempo->input_reset_timer, tap_tempo->reset_interval_ticks);
}

static void set_durations(tap_tempo_t* tap_tempo, uint32_t tempo)
{
	tap_tempo->current_tempo = CLAMP(tempo, TAP_TEMPO_MIN_BPM, TAP_TEMPO_MAX_BPM);
	uint32_t period_ticks = tempo_to_period_ticks(tap_tempo->tick_frequency_hz, tap_tempo->current_tempo);
	
	tap_tempo->tick_remainder = tempo_to_tick_remainder(tap_tempo->tick_frequency_hz, tap_tempo->current_tempo);
	tap_tempo->remainder_accumulator = 0U;
	tap_tempo->high_duration_ticks = PERCENTAGE(period_ticks, tap_tempo->duty_cycle_percentage);
	tap_tempo->low_duration_ticks = period_ticks - tap_tempo->high_duration_ticks;
	
	if (tap_tempo->on_new_tempo != NULL)
	{
		tap_tempo->on_new_tempo(tap_tempo->on_new_tempo_ctx, tap_tempo->current_tempo);
	}
}

static void start_indicator_phase(tap_tempo_t* tap_tempo)
{
	tap_tempo->set_indicator(tap_tempo->indicator_state);

	uint32_t duration_ticks = tap_tempo->indicator_state == TAP_TEMPO_INDICATOR_STATE_LOW
		? tap_tempo->low_duration_ticks
		: tap_tempo->high_duration_ticks;
	
	if (tap_tempo->indicator_state == TAP_TEMPO_INDICATOR_STATE_HIGH)
		tap_tempo->remainder_accumulator += tap_tempo->tick_remainder;
	
	if (tap_tempo->remainder_accumulator >= tap_tempo->current_tempo)
	{
		tap_tempo->remainder_accumulator -= tap_tempo->current_tempo;
		duration_ticks++;
	}

	Timer_Start(&tap_tempo->indicator_timer, duration_ticks);
}

static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint8_t tempo_bpm)
{
	return MIN_TO_SEC * tick_freq_hz / tempo_bpm;
}

static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint8_t tempo_bpm)
{
	return (MIN_TO_SEC * tick_freq_hz) % tempo_bpm;
}

static inline uint32_t period_ticks_to_tempo(uint32_t tick_freq_hz, uint32_t period_ticks)
{
	return MIN_TO_SEC * tick_freq_hz / period_ticks;
}
