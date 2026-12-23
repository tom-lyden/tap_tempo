#include <f401_re_hal.h>
#include <tap_tempo.h>
#include <stdbool.h>

#define TICK_FREQUENCY_HZ (1000)

int main(void)
{
	if (Ticks_Init(TICKS_CLK_SRC_HSE, TICK_FREQUENCY_HZ) != true)
	{
		while (1);
	}

	tap_tempo_t tap_tempo;
	tap_tempo_cfg_t tap_tempo_cfg =
	{
		.get_ticks             = Ticks_GetTick,
		.tick_frequency_hz     = TICK_FREQUENCY_HZ,
		.duty_cycle_percentage = TAP_TEMPO_DEFAULT_DUTY_CYCLE,
		.initial_tempo         = TAP_TEMPO_DEFAULT_BPM
	};

	TapTempo_Init(&tap_tempo, &tap_tempo_cfg);
	TapTempo_Start(&tap_tempo);

	while (1)
	{
		TapTempo_Update(&tap_tempo);
	}

	return 0;
}
