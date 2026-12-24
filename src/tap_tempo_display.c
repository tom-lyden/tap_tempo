//
// Created by tomly on 23/12/2026.
//

#include <tap_tempo_display.h>

#include <board_definition.h>
#include <text_renderer.h>
#include <string.h>
#include <i2c.h>

#define TEMPO_STR_BUF_LEN (6)
#define DISPLAY_TEXT_SCALE (3)
#define DISPLAY_TEXT_POS_X (SSD1306_NUM_COLUMNS / 2)
#define DISPLAY_TEXT_POS_Y (SSD1306_NUM_ROWS / 2)
#define DISPLAY_TEXT_ALIGNMENT (TEXT_ALIGNMENT_MIDDLE_CENTER)
#define SSD1306_PAGE_REQUEST_TIMEOUT_TICKS (10)

static void set_pixel(void* ctx, uint8_t x, uint8_t y, bool value);
static void uint_to_str(uint32_t value, char* str);
static void reverse_str(char* str);

bool TapTempo_DisplayInit(tap_tempo_display_t* display)
{
	i2c_cfg_t i2c_cfg =
	{
		.sda_pin = SSD1306_I2C_SDA_PIN,
		.scl_pin = SSD1306_I2C_SCL_PIN,
		.clk_freq_hz = CLK_MODE_FAST_FREQ_HZ,
		.clk_mode = I2C_CLK_MODE_FAST_DC_2,
		.timeout_ticks = SSD1306_PAGE_REQUEST_TIMEOUT_TICKS
	};
	
	I2C_Init(&i2c_cfg);
	
	return SSD1306_Init(&display->ssd1306, SSD1306_I2C_BUS);
}

void TapTempo_DisplaySet(tap_tempo_display_t* display, uint16_t tempo)
{
	char tempo_str[TEMPO_STR_BUF_LEN] = { 0 };
	uint_to_str(tempo, tempo_str);
	
	ssd1306_t* ssd1306 = &display->ssd1306;
	
	text_renderer_t text_renderer = 
	{
		.set_pixel = set_pixel,
		.ctx = ssd1306,
		.width = SSD1306_NUM_COLUMNS,
		.height = SSD1306_NUM_ROWS,
		.scale = DISPLAY_TEXT_SCALE,
		.pos_x = DISPLAY_TEXT_POS_X,
		.pos_y = DISPLAY_TEXT_POS_Y,
		.alignment = DISPLAY_TEXT_ALIGNMENT,
		.text = tempo_str
	};
	
	SSD1306_SetAllPixels(ssd1306, false);
	
	Text_Renderer_Render(&text_renderer);
	
	SSD1306_Draw(ssd1306);
}

void TapTempo_DisplayUpdate(tap_tempo_display_t* display)
{
	I2C_Update();
		
	SSD1306_Update(&display->ssd1306);
}

static void set_pixel(void* ctx, uint8_t x, uint8_t y, bool value)
{
	ssd1306_t* ssd1306 = (ssd1306_t *)ctx;
	SSD1306_SetPixel(ssd1306, x, y, value);
}

static void uint_to_str(uint32_t value, char* str)
{
	uint8_t i = 0;
	
	do
	{
		const uint8_t base = 10;
		
		uint8_t digit = value % base;
		str[i] = digit + '0';
		
		value /= base;
		i++;
	} while (value > 0);
	
	str[i] = '\0';
	
	reverse_str(str);
}

static void reverse_str(char* str)
{
	char* front = str;
	char* back = str + strlen(str) - 1;
	
	while (front < back)
	{
		char tmp = *front;
		*front = *back;
		*back = tmp;
		
		front++;
		back--;
	}
}
