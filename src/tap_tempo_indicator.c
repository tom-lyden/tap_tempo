//
// Created by tomly on 23/12/2026.
//

#include <tap_tempo_indicator.h>
#include <gpio.h>
#include <board_definition.h>
#include <math_utils.h>
#include <timer.h>

static void set_durations(tap_tempo_indicator_t* indicator, uint32_t tempo);
static void start_phase(tap_tempo_indicator_t* indicator);
static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint8_t tempo_bpm);
static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint8_t tempo_bpm);

void TapTempo_IndicatorInit(tap_tempo_indicator_t* indicator, tap_tempo_indicator_cfg_t* cfg)
{
	gpio_cfg_t gpio_output_init =
	{
		.mode = GPIO_MODE_OUTPUT,
	};
	
	indicator->tick_frequency_hz = cfg->tick_frequency_hz;
	indicator->duty_cycle_percentage = cfg->duty_cycle_percentage;

	GPIO_Init(LED_GPIO_PORT, LED_PIN, &gpio_output_init);

	GPIO_Write(LED_GPIO_PORT, LED_PIN, GPIO_STATE_LOW);

	Timer_Init(&indicator->phase_timer, cfg->get_ticks);
}

void TapTempo_IndicatorSet(tap_tempo_indicator_t* indicator, uint32_t tempo)
{
	set_durations(indicator, tempo);

	indicator->period_phase = true;
	start_phase(indicator);
}

void TapTempo_IndicatorUpdate(tap_tempo_indicator_t* indicator)
{
	if (Timer_GetState(&indicator->phase_timer) == TIMER_EXPIRED)
	{
		indicator->period_phase = !indicator->period_phase;

		start_phase(indicator);
	}
}

static void set_durations(tap_tempo_indicator_t* indicator, uint32_t tempo)
{
	uint32_t period_ticks = tempo_to_period_ticks(indicator->tick_frequency_hz, tempo);
	
	indicator->remainder_denominator = tempo;
	indicator->tick_remainder = tempo_to_tick_remainder(indicator->tick_frequency_hz, tempo);
	indicator->remainder_accumulator = 0U;
	indicator->high_duration_ticks = PERCENTAGE(period_ticks, indicator->duty_cycle_percentage);
	indicator->low_duration_ticks = period_ticks - indicator->high_duration_ticks;
}

static void start_phase(tap_tempo_indicator_t* indicator)
{
	gpio_state_t led_state = indicator->period_phase ? GPIO_STATE_HIGH : GPIO_STATE_LOW;
	GPIO_Write(LED_GPIO_PORT, LED_PIN, led_state);

	uint32_t duration_ticks = indicator->period_phase
		? indicator->high_duration_ticks
		: indicator->low_duration_ticks;
	
	if (indicator->period_phase)
		indicator->remainder_accumulator += indicator->tick_remainder;
	
	if (indicator->remainder_accumulator >= indicator->remainder_denominator)
	{
		indicator->remainder_accumulator -= indicator->remainder_denominator;
		duration_ticks++;
	}

	Timer_Start(&indicator->phase_timer, duration_ticks);
}

static inline uint32_t tempo_to_period_ticks(uint32_t tick_freq_hz, uint8_t tempo_bpm)
{
	return MIN_TO_SEC * tick_freq_hz / tempo_bpm;
}

static inline uint32_t tempo_to_tick_remainder(uint32_t tick_freq_hz, uint8_t tempo_bpm)
{
	return (MIN_TO_SEC * tick_freq_hz) % tempo_bpm;
}
