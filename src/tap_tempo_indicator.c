//
// Created by tomly on 23/12/2026.
//

#include <tap_tempo_indicator.h>
#include <gpio.h>
#include <board_definition.h>

void TapTempo_IndicatorInit(void)
{
	gpio_cfg_t gpio_output_init =
	{
		.mode = GPIO_MODE_OUTPUT,
	};

	GPIO_Init(LED_GPIO_PORT, LED_PIN, &gpio_output_init);

	GPIO_Write(LED_GPIO_PORT, LED_PIN, GPIO_STATE_LOW);
}

void TapTempo_IndicatorSet(tap_tempo_indicator_state_t state)
{
	gpio_state_t led_state = state == TAP_TEMPO_INDICATOR_STATE_HIGH ? GPIO_STATE_HIGH : GPIO_STATE_LOW;
	GPIO_Write(LED_GPIO_PORT, LED_PIN, led_state);
}
