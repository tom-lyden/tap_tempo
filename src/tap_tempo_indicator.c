//
// Created by tomly on 23/12/2026.
//

#include <tap_tempo_indicator.h>
#include <gpio.h>
#include <board_definition.h>
#include <math_utils.h>

static void set_durations(tap_tempo_indicator_t* indicator, uint16_t tempo);
static void enter_phase(tap_tempo_indicator_t* indicator, bool is_high);
static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint16_t tempo_bpm);
static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint16_t tempo_bpm);

void TapTempo_IndicatorInit(tap_tempo_indicator_t* indicator, const tap_tempo_indicator_cfg_t* cfg)
{
	indicator->get_ticks = cfg->get_ticks;
	indicator->tick_frequency_hz = cfg->tick_frequency_hz;
	indicator->duty_cycle_percentage = cfg->duty_cycle_percentage;

	gpio_cfg_t gpio_output_init =
	{
		.mode = GPIO_MODE_OUTPUT,
	};
	
	GPIO_Init(LED_GPIO_PORT, LED_PIN, &gpio_output_init);
	GPIO_Write(LED_GPIO_PORT, LED_PIN, GPIO_STATE_LOW);
}

void TapTempo_IndicatorSet(tap_tempo_indicator_t* indicator, uint16_t tempo)
{
	set_durations(indicator, tempo);

	indicator->phase_start_ticks = indicator->get_ticks();
	enter_phase(indicator, true);
}

void TapTempo_IndicatorUpdate(tap_tempo_indicator_t* indicator)
{
	if (indicator->phase_duration_ticks > indicator->get_ticks() - indicator->phase_start_ticks)
		return;
	
	indicator->phase_start_ticks += indicator->phase_duration_ticks;
	enter_phase(indicator, !indicator->is_high);
}

static void set_durations(tap_tempo_indicator_t* indicator, uint16_t tempo)
{
	uint32_t period_ticks = tempo_to_period_ticks(indicator->tick_frequency_hz, tempo);
	
	indicator->tick_remainder = tempo_to_tick_remainder(indicator->tick_frequency_hz, tempo);
	indicator->remainder_denominator = tempo;
	indicator->remainder_accumulator = 0U;
	indicator->high_duration_ticks = PERCENTAGE(period_ticks, indicator->duty_cycle_percentage);
	indicator->low_duration_ticks = period_ticks - indicator->high_duration_ticks;
}

static void enter_phase(tap_tempo_indicator_t* indicator, bool is_high)
{
	indicator->is_high = is_high;
	
	GPIO_Write(LED_GPIO_PORT, LED_PIN, is_high ? GPIO_STATE_HIGH : GPIO_STATE_LOW);

	indicator->phase_duration_ticks = indicator->is_high ? indicator->high_duration_ticks : indicator->low_duration_ticks;
	
	// Only applies rounding every period
	if (!is_high)
		return;
	
	indicator->remainder_accumulator += indicator->tick_remainder;
	
	if (indicator->remainder_accumulator >= indicator->remainder_denominator)
	{
		indicator->remainder_accumulator -= indicator->remainder_denominator;
		indicator->phase_duration_ticks++;
	}
}

static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint16_t tempo_bpm)
{
	return MIN_TO_SEC * tick_freq_hz / tempo_bpm;
}

static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint16_t tempo_bpm)
{
	return (MIN_TO_SEC * tick_freq_hz) % tempo_bpm;
}
