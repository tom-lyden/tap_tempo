//
// Created by tomly on 23/12/2026.
//

#include <tap_tempo_input.h>

#include <board_definition.h>
#include <cqueue.h>
#include <math_utils.h>

#define DEBOUNCE_MSEC (10)

static void input_button_release(void* ctx);
static void input_button_press(void* ctx);
static inline uint32_t period_ticks_to_tempo(uint32_t tick_freq_hz, uint32_t period_ticks);

bool TapTempo_InputInit(tap_tempo_input_t* input, tap_tempo_input_cfg_t* cfg)
{
	button_cfg_t button_cfg =
	{
		.on_press       = { .callback = input_button_press, .arg = input },
		.on_release     = { .callback = input_button_release, .arg = input },
		.debounce_ticks = cfg->tick_frequency_hz * DEBOUNCE_MSEC / 1000,
		.get_ticks      = cfg->get_ticks,
		.gpio_port      = BUTTON_GPIO_PORT,
		.gpio_pin       = BUTTON_PIN,
		.active_level   = BUTTON_ACTIVE_HIGH
	};
	
	input->get_ticks = cfg->get_ticks;
	input->tick_frequency_hz = cfg->tick_frequency_hz;
	input->reset_interval_ticks = cfg->ticks_to_reset;

	input->interval_tick_sum = 0;
	input->previous_tap_ticks = 0;
	input->has_previous_tap = false;
	
	input->on_new_tempo = cfg->on_new_tempo;
	input->on_new_tempo_arg = cfg->on_new_tempo_arg;

	CQueue_Init(&input->interval_queue, input->interval_buffer, TAP_TEMPO_INTERVAL_BUFFER_CAPACITY);
	
	Timer_Init(&input->input_reset_timer, cfg->get_ticks);

	gpio_cfg_t gpio_output_init =
	{
		.mode = GPIO_MODE_OUTPUT,
	};
	
	GPIO_Init(LED_GPIO_PORT, LED_PIN, &gpio_output_init);
	
	return Button_Init(&input->button, &button_cfg);
}

void TapTempo_InputUpdate(tap_tempo_input_t* input)
{
	Button_Update(&input->button);
	
	if (Timer_GetState(&input->input_reset_timer) == TIMER_EXPIRED)
	{
		input->has_previous_tap = false;
		input->previous_tap_ticks = 0;
		input->interval_tick_sum = 0;
		CQueue_Clear(&input->interval_queue);

		Timer_Stop(&input->input_reset_timer);
	}
}

void input_button_press(void* ctx)
{
	tap_tempo_input_t* input = (tap_tempo_input_t*)ctx;
	
	GPIO_Write(LED_GPIO_PORT, LED_PIN, GPIO_STATE_HIGH);
	
	Timer_Stop(&input->input_reset_timer);

	uint32_t current_ticks = Ticks_GetTick();

	if (!input->has_previous_tap)
	{
		input->previous_tap_ticks = current_ticks;
		input->has_previous_tap = true;
		return;
	}

	uint32_t new_interval = current_ticks - input->previous_tap_ticks;
	input->previous_tap_ticks = current_ticks;

	if (CQueue_IsFull(&input->interval_queue))
	{
		uint32_t oldest_interval = 0;
		if (!CQueue_Pop(&input->interval_queue, &oldest_interval))
			return;

		input->interval_tick_sum -= oldest_interval;
	}

	if (!CQueue_Push(&input->interval_queue, new_interval))
		return;

	input->interval_tick_sum += new_interval;

	uint8_t num_intervals = CQueue_Count(&input->interval_queue);
	if (num_intervals < TAP_TEMPO_MIN_INTERVALS_FOR_TEMPO)
		return;

	uint32_t period_ticks = input->interval_tick_sum / num_intervals;
	uint32_t new_tempo = period_ticks_to_tempo(input->tick_frequency_hz, period_ticks);
	
	input->on_new_tempo(input->on_new_tempo_arg, new_tempo);
}

void input_button_release(void* ctx)
{
	tap_tempo_input_t* input = (tap_tempo_input_t*)ctx;
	
	GPIO_Write(LED_GPIO_PORT, LED_PIN, GPIO_STATE_LOW);
	
	Timer_Start(&input->input_reset_timer, input->reset_interval_ticks);
}

static inline uint32_t period_ticks_to_tempo(uint32_t tick_freq_hz, uint32_t period_ticks)
{
	return MIN_TO_SEC * tick_freq_hz / period_ticks;
}
