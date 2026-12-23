//
// Created by tomly on 17/09/2026.
//

#include <tap_tempo.h>
#include <math_utils.h>
#include <tap_tempo_display.h>
#include <tap_tempo_indicator.h>
#include <tap_tempo_input.h>

#define RESET_INTERVAL_TICKS(freq) (12 * (freq) * (MIN_TO_SEC) / ((TAP_TEMPO_MIN_BPM) * 10)) // 120% of max period time

static void on_new_tempo(void* ctx, uint16_t tempo);

bool TapTempo_Init(tap_tempo_t* tap_tempo, const tap_tempo_cfg_t* cfg)
{
	tap_tempo_indicator_cfg_t tap_tempo_indicator_cfg =
	{
		.duty_cycle_percentage = CLAMP(cfg->duty_cycle_percentage, TAP_TEMPO_MIN_DUTY_CYCLE, TAP_TEMPO_MAX_DUTY_CYCLE),
		.tick_frequency_hz = cfg->tick_frequency_hz,
		.get_ticks = cfg->get_ticks,
	};
	
	TapTempo_IndicatorInit(&tap_tempo->indicator, &tap_tempo_indicator_cfg);
	
	uint32_t ticks_to_reset = RESET_INTERVAL_TICKS(cfg->tick_frequency_hz);
	
	tap_tempo_input_cfg_t tap_tempo_input_cfg = 
	{
		.get_ticks = cfg->get_ticks,
		.tick_frequency_hz = cfg->tick_frequency_hz,
		.reset_interval_ticks = ticks_to_reset,
		.on_new_tempo = on_new_tempo,
		.on_new_tempo_arg = tap_tempo
	};
	
	if (!TapTempo_InputInit(&tap_tempo->input, &tap_tempo_input_cfg))
		return false;
	
	if (!TapTempo_DisplayInit(&tap_tempo->display))
		return false;
	
	on_new_tempo(tap_tempo, cfg->initial_tempo);
	
	return true;
}

void TapTempo_Update(tap_tempo_t* tap_tempo)
{
	TapTempo_InputUpdate(&tap_tempo->input);

	TapTempo_IndicatorUpdate(&tap_tempo->indicator);
	TapTempo_DisplayUpdate(&tap_tempo->display);
}

static void on_new_tempo(void* ctx, uint16_t tempo)
{
	tap_tempo_t* tap_tempo = (tap_tempo_t*)ctx;
	
	uint16_t current_tempo = CLAMP(tempo, TAP_TEMPO_MIN_BPM, TAP_TEMPO_MAX_BPM);
	
	TapTempo_IndicatorSet(&tap_tempo->indicator, current_tempo);
	TapTempo_DisplaySet(&tap_tempo->display, current_tempo);
}
