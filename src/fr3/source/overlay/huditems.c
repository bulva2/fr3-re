/* \fr3\source\overlay\huditems.c: the panels, bars and messages of the head-up display. The path is from its error message; the names
   are ours. Original range 0x52fd70-0x5325ba. */

#include <stddef.h>
#include <wchar.h>
#include <as_spch.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <fontsys.h>
#include <fpu.h>
#include <gameflow.h>
#include <maths.h>
#include <safestr.h>
#include <translat.h>
#include <ui_sys.h>
#include <hud.h>
#include <huditems.h>
#include "../database/db_car.h"

#define TEXT_LENGTH 32
#define BONUS_TEXT_LENGTH 64
#define NUMBER_OF_BOOST_BITS 10
#define BOOST_BITS 10.0f
#define ITEM_TIME 0.33333f
#define ROW_HEIGHT 17.0f
#define ROW_OFFSET 0.16667f
#define COUNTDOWN_X 320.0f
#define COUNTDOWN_Y 260.0f

/* the three rows of times. Source uncertain: written like the first one, the second changes registers */
#define LAP_TIME_PANEL_Y(row) (hud_items_layout->lap_time_panel_y[row])
#define LAP_TIME_TEXT_Y(row) (*(float *)((unsigned int)hud_items_layout + (row) * sizeof(float) + offsetof(HUD_LAYOUT, lap_time_y)))

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

extern RGB_COLOUR overlay_colour_gold;
extern RGB_COLOUR hud_col_red;
extern RGB_COLOUR hud_col_black;
extern RGB_COLOUR hud_col_orange;
extern RGB_COLOUR hud_col_black_semi_transparent;
extern RGB_COLOUR hud_col_dark_gray;
extern RGB_COLOUR hud_col_light_blue;
extern RGB_COLOUR hud_col_white;
extern RGB_COLOUR hud_col_green;

extern void release_session_cars(void);
extern void show_duel_opponents(void);
extern void set_hud_item_graphic(HUD_ITEM *item, HUD_GRAPHIC *graphic);
extern void hud_draw_filled_box(float x1, float y1, float x2, float y2, RGB_COLOUR colour);

RGB_COLOUR hud_col_boost_second = { 0x37, 0x93, 0xe1, 0xff };
RGB_COLOUR hud_col_boost_first = { 0x5f, 0xc6, 0xf0, 0xff };

HUD_LAYOUT *hud_items_layout;

// FUNCTION: 0x52fd70
void set_hud_items_layout(HUD_LAYOUT *layout)
{
	hud_items_layout = layout;
}

// FUNCTION: 0x52fd80
void hud_draw_position(int text, int position, int number_of_cars, int highlight)
{
	HUD_GRAPHIC *graphic = get_hud_position_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];

	hud_draw_formatted_texture_graphic(hud_items_layout->position_panel_x, hud_items_layout->position_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT,
		graphic, &hud_col_black_semi_transparent, 1);
	add_hud_text_item(hud_items_layout->position_label_x, hud_items_layout->position_label_y, get_text(text), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
	position = CLAMP(position, 0, number_of_cars);
	if (highlight)
		safe_swprintf(buffer, TEXT_LENGTH, L"X>%d<D/%d", position, number_of_cars);
	else
		safe_swprintf(buffer, TEXT_LENGTH, L">%d<D/%d", position, number_of_cars);
	add_hud_text_item(hud_items_layout->position_x, hud_items_layout->position_y, buffer, &hud_col_white, 3, 0, HUD_JUSTIFICATION_TOP_RIGHT, 1);
}

// FUNCTION: 0x52fe30
void hud_draw_cars_left(int text, int number_of_cars)
{
	HUD_GRAPHIC *graphic = get_hud_position_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];

	hud_draw_formatted_texture_graphic(hud_items_layout->position_panel_x, hud_items_layout->position_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT,
		graphic, &hud_col_black_semi_transparent, 1);
	add_hud_text_item(hud_items_layout->position_label_x, hud_items_layout->position_label_y, get_text(text), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
	number_of_cars = number_of_cars < 0 ? 0 : number_of_cars;
	if (!number_of_cars)
		safe_swprintf(buffer, TEXT_LENGTH, L"G<%d", number_of_cars);
	else
		safe_swprintf(buffer, TEXT_LENGTH, L"<%d", number_of_cars);
	add_hud_text_item(hud_items_layout->position_x, hud_items_layout->position_y, buffer, &hud_col_white, 3, 0, HUD_JUSTIFICATION_TOP_RIGHT, 1);
}

// FUNCTION: 0x52fee0
void hud_draw_lap(int text, int lap, int number_of_laps)
{
	HUD_GRAPHIC *graphic = get_hud_lap_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];

	hud_draw_formatted_texture_graphic(hud_items_layout->lap_panel_x, hud_items_layout->lap_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_RIGHT,
		graphic, &hud_col_black_semi_transparent, 1);
	add_hud_text_item(hud_items_layout->lap_label_x, hud_items_layout->lap_label_y, get_text(text), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
	lap = CLAMP(lap, 0, number_of_laps);
	safe_swprintf(buffer, TEXT_LENGTH, L">%d<D/%d", lap, number_of_laps);
	add_hud_text_item(hud_items_layout->lap_x, hud_items_layout->lap_y, buffer, &hud_col_white, 3, 0, HUD_JUSTIFICATION_TOP_LEFT, 1);
}

// FUNCTION: 0x52ff80
void hud_draw_lap_times(float lap_time, float last_lap_time, float best_lap_time)
{
	wchar_t time_buffer[TEXT_LENGTH];
	wchar_t buffer[TEXT_LENGTH];
	HUD_GRAPHIC *graphic = get_hud_timer_panel_graphic();
	float x = hud_items_layout->lap_time_panel_x;
	float text_x = hud_items_layout->lap_time_x;
	int row = 0;

	if (lap_time >= 0.0f)
	{
		hud_draw_formatted_texture_graphic(x, hud_items_layout->lap_time_panel_y[0], 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_RIGHT,
			graphic, &hud_col_black_semi_transparent, 0);
		get_formatted_time_from_float_seconds(lap_time, time_buffer);
		safe_wcscpy(buffer, TEXT_LENGTH, get_text(0x300));
		safe_wcscat(buffer, TEXT_LENGTH, L" ");
		safe_wcscat(buffer, TEXT_LENGTH, time_buffer);
		add_hud_text_item(text_x, hud_items_layout->lap_time_y[0], buffer, &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
		row++;
	}
	if (get_gameflow_gameflow_type() != 3)
	{
		if (last_lap_time > 0.0f)
		{
			hud_draw_formatted_texture_graphic(x, LAP_TIME_PANEL_Y(row), 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_RIGHT,
				graphic, &hud_col_black_semi_transparent, 0);
			get_formatted_time_from_float_seconds(last_lap_time, time_buffer);
			safe_wcscpy(buffer, TEXT_LENGTH, get_text(0x30b));
			safe_wcscat(buffer, TEXT_LENGTH, L" ");
			safe_wcscat(buffer, TEXT_LENGTH, time_buffer);
			add_hud_text_item(text_x, LAP_TIME_TEXT_Y(row), buffer, &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
			row++;
		}
		if (best_lap_time > 0.0f)
		{
			hud_draw_formatted_texture_graphic(hud_items_layout->lap_time_panel_x, LAP_TIME_PANEL_Y(row), 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_RIGHT,
				graphic, &hud_col_black_semi_transparent, 0);
			get_formatted_time_from_float_seconds(best_lap_time, time_buffer);
			safe_wcscpy(buffer, TEXT_LENGTH, get_text(0x2fd));
			safe_wcscat(buffer, TEXT_LENGTH, L" ");
			safe_wcscat(buffer, TEXT_LENGTH, time_buffer);
			add_hud_text_item(text_x, LAP_TIME_TEXT_Y(row), buffer, &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
		}
	}
}

/* two rows of ten bits: the boosts that are left, or both filling up when new ones were won */
// FUNCTION: 0x5301c0
void hud_draw_boosts(float time, float maximum_time, int number_of_boosts, int new_boosts)
{
	int partial;
	HUD_GRAPHIC *graphic;
	int first;
	RGB_COLOUR top_colour;
	float fraction;
	int second;
	int bit;
	int bottom;
	RGB_COLOUR bottom_colour;
	float y1;
	float x1;
	float y2;
	int top;
	float bits;
	int loop;

	top = 0;
	bottom = 0;
	graphic = get_hud_boost_panel_graphic();
	hud_draw_formatted_texture_graphic(hud_items_layout->boosts_panel_x, hud_items_layout->boosts_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT,
		graphic, &hud_col_black_semi_transparent, 0);
	graphic = get_hud_boost_bit_graphic();
	if (new_boosts)
	{
		first = -1;
		second = -2;
	}
	else
	{
		first = 1;
		second = 2;
	}
	bits = time / maximum_time;
	bits *= BOOST_BITS;
	float_to_int(bits, &partial);
	fraction = frac(bits);
	if (new_boosts)
	{
		top = partial;
		bottom = partial;
	}
	else if (number_of_boosts == 2)
	{
		top_colour = hud_col_orange;
		bottom = NUMBER_OF_BOOST_BITS;
		bottom_colour = hud_col_orange;
		top = NUMBER_OF_BOOST_BITS;
	}
	else if (number_of_boosts == 1)
	{
		bottom = NUMBER_OF_BOOST_BITS;
		bottom_colour = hud_col_orange;
		top = partial;
	}
	else if (number_of_boosts == 0)
	{
		top_colour = hud_col_dark_gray;
		top = 0;
		bottom = partial;
	}
	for (loop = 0; loop < NUMBER_OF_BOOST_BITS; loop++)
	{
		float offset;
		float x2;

		offset = 0.0f;
		if (loop > 0)
			offset = (graphic->width + 1.0f) * loop;
		x1 = hud_items_layout->boost_bar_x * get_hud_x_scale() + offset;
		x2 = x1 + graphic->width;
		if (number_of_boosts == 1 || new_boosts)
		{
			bit = top;
			if (!new_boosts)
			{
				float_to_int(fraction * BOOST_BITS, &bit);
				bit -= NUMBER_OF_BOOST_BITS - top;
			}
			if (loop <= top && time > 0.0f)
			{
				if (loop == bit)
					top_colour = overlay_colour_gold;
				else if (loop == bit + first)
					top_colour = hud_col_boost_first;
				else if (loop == bit + second)
					top_colour = hud_col_boost_second;
				else
					top_colour = hud_col_orange;
			}
			else
				top_colour = hud_col_dark_gray;
		}
		y1 = hud_items_layout->boost_bar_y * get_hud_y_scale();
		y2 = y1 + graphic->height;
		draw_texture_graphic(x1, y1, x2, y2, graphic->graphic, top_colour);
		if (number_of_boosts == 0 || new_boosts)
		{
			bit = bottom;
			if (!new_boosts)
			{
				float_to_int(fraction * BOOST_BITS, &bit);
				bit -= NUMBER_OF_BOOST_BITS - bottom;
			}
			if (loop <= bottom && time > 0.0f)
			{
				if (loop == bit)
					bottom_colour = overlay_colour_gold;
				else if (loop == bit + first)
					bottom_colour = hud_col_boost_first;
				else if (loop == bit + second)
					bottom_colour = hud_col_boost_second;
				else
					bottom_colour = hud_col_orange;
			}
			else
				bottom_colour = hud_col_dark_gray;
		}
		y1 = hud_items_layout->boosts_y * get_hud_y_scale();
		y2 = y1 + graphic->height;
		draw_texture_graphic(x1, y1, x2, y2, graphic->graphic, bottom_colour);
	}
	add_hud_text_item(hud_items_layout->boosts_label_x, hud_items_layout->boosts_label_y, get_text(0x32c), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
}

// FUNCTION: 0x530500
void hud_draw_boosting(float time, float maximum_time, float flash, int boosting_type)
{
	int loop;
	int bit;
	RGB_COLOUR colour;
	int second = 0;
	int whole = 0;
	float fraction;
	float y1;
	float y2;
	int first = 0;
	HUD_GRAPHIC *graphic = get_hud_boost_panel2_graphic();
	float bits;

	hud_draw_formatted_texture_graphic(hud_items_layout->boosts_panel_x, hud_items_layout->boosts_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT,
		graphic, &hud_col_black_semi_transparent, 0);
	graphic = get_hud_boost_bit_graphic();
	switch (boosting_type)
	{
		case 1:
			break;
		case 2:
			first = 1;
			second = 2;
			break;
		case 3:
			whole = 0;
			colour = hud_col_dark_gray;
			break;
		case 4:
			break;
	}
	bits = time / maximum_time * BOOST_BITS;
	float_to_int(bits, &whole);
	fraction = frac(bits);
	for (loop = 0; loop < NUMBER_OF_BOOST_BITS; loop++)
	{
		float x1;
		float x2;
		float offset = 0.0f;

		if (loop > 0)
			offset = (graphic->width + 1.0f) * loop;
		x1 = hud_items_layout->boost_bar_x * get_hud_x_scale() + offset;
		x2 = x1 + graphic->width;
		if (boosting_type != 3)
		{
			bit = whole;
			if (boosting_type != 4)
			{
				float_to_int(fraction * BOOST_BITS, &bit);
				bit -= NUMBER_OF_BOOST_BITS - whole;
			}
			if (loop <= whole && time > 0.0f)
			{
				switch (boosting_type)
				{
					case 1:
						colour = hud_col_orange;
						break;
					case 2:
						if (loop == bit)
							colour = overlay_colour_gold;
						else if (loop == bit + first)
							colour = hud_col_boost_first;
						else if (loop == bit + second)
							colour = hud_col_boost_second;
						else
							colour = hud_col_orange;
						break;
					case 4:
						if (loop == bit)
						{
							colour = overlay_colour_gold;
							colour.r = (unsigned char)((overlay_colour_gold.r - hud_col_orange.r) * flash + hud_col_orange.r);
							colour.g = (unsigned char)((overlay_colour_gold.g - hud_col_orange.g) * flash + hud_col_orange.g);
							colour.b = (unsigned char)((overlay_colour_gold.b - hud_col_orange.b) * flash + hud_col_orange.b);
							colour.a = 0xff;
						}
						else
							colour = hud_col_orange;
						break;
					default:
#line 733 "\fr3\source\overlay\huditems.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Unhandled hud_boosting_type %d", boosting_type);
						break;
				}
			}
			else
				colour = hud_col_dark_gray;
		}
		y1 = hud_items_layout->boost_bar_y * get_hud_y_scale();
		y2 = y1 + graphic->height;
		draw_texture_graphic(x1, y1, x2, y2, graphic->graphic, colour);
	}
	add_hud_text_item(hud_items_layout->boosts_label_x, hud_items_layout->boosts_y, get_text(0x1f3), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
}

// FUNCTION: 0x5307f0
void hud_draw_position_text(wchar_t *text)
{
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();

	hud_draw_formatted_texture_graphic(hud_items_layout->small_position_panel_x, hud_items_layout->small_position_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT_MIRRORED,
		graphic, &hud_col_black_semi_transparent, 0);
	add_hud_text_item(hud_items_layout->small_position_x, hud_items_layout->small_position_y, text, &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
}

// FUNCTION: 0x530850
void hud_draw_drafting_power(float value, float maximum_value)
{
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();
	float power;

	hud_draw_formatted_texture_graphic(hud_items_layout->drafting_panel_x, hud_items_layout->drafting_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT_MIRRORED,
		graphic, &hud_col_black_semi_transparent, 0);
	power = value / maximum_value;
	power = CLAMP(power, 0.0f, 1.0f);
	if (power > 0.0f)
		power = CLAMP(power, 0.02f, 1.0f);
	graphic = get_hud_power_over_graphic();
	hud_draw_power_bar(hud_items_layout->drafting_bar_x, hud_items_layout->drafting_bar_y, power, HUD_JUSTIFICATION_TOP_LEFT, hud_col_red,
		graphic, 0);
}

// FUNCTION: 0x530950
void hud_draw_time_remaining(int text, float time, int highlight)
{
	HUD_GRAPHIC *graphic = get_hud_time_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];
	int minutes;
	int seconds;
	int milliseconds;

	hud_draw_formatted_texture_graphic(hud_items_layout->time_remaining_panel_x, hud_items_layout->time_remaining_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_RIGHT,
		graphic, &hud_col_black_semi_transparent, 1);
	add_hud_text_item(hud_items_layout->time_remaining_label_x, hud_items_layout->time_remaining_label_y, get_text(text), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
	get_time_components_from_float_seconds(time, &minutes, &seconds, &milliseconds);
	if (time < 10.0f && highlight)
		safe_swprintf(buffer, TEXT_LENGTH, L"X>%02d:%02d<.%02d", minutes, seconds, milliseconds);
	else
		safe_swprintf(buffer, TEXT_LENGTH, L"D>%02d:%02d<.%02d", minutes, seconds, milliseconds);
	add_hud_text_item(hud_items_layout->time_remaining_x, hud_items_layout->time_remaining_y, buffer, &hud_col_white, 1, 0, HUD_JUSTIFICATION_TOP_LEFT, 1);
}

// FUNCTION: 0x530a30
void hud_draw_bonus_time(float time)
{
	HUD_GRAPHIC *graphic = get_hud_time_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];
	int milliseconds;
	int seconds;
	int minutes;

	hud_draw_formatted_texture_graphic(hud_items_layout->lap_panel_x, hud_items_layout->lap_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_RIGHT,
		graphic, &hud_col_black_semi_transparent, 0);
	add_hud_text_item(hud_items_layout->lap_label_x, hud_items_layout->lap_label_y, get_text(0x32d), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
	get_time_components_from_float_seconds(time, &minutes, &seconds, &milliseconds);
	safe_swprintf(buffer, TEXT_LENGTH, L"D>%02d:%02d<.%02d", minutes, seconds, milliseconds);
	add_hud_text_item(hud_items_layout->lap_x, hud_items_layout->lap_y, buffer, &hud_col_white, 1, 0, HUD_JUSTIFICATION_TOP_LEFT, 1);
}

// FUNCTION: 0x530af0
void hud_draw_laps_left(int lap, int number_of_laps)
{
	HUD_GRAPHIC *graphic = get_hud_timer_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];

	hud_draw_formatted_texture_graphic(0.0f, 87.0f, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT,
		graphic, &hud_col_black_semi_transparent, 0);
	safe_swprintf(buffer, TEXT_LENGTH, L"%s %d/%d", get_text(0x2fc), lap, number_of_laps);
	add_hud_text_item(170.0f, 87.0f, buffer, &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
}

// FUNCTION: 0x530b70
void hud_draw_target_car(int text)
{
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();

	hud_draw_formatted_texture_graphic(hud_items_layout->target_car_panel_x, hud_items_layout->target_car_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT_MIRRORED,
		graphic, &hud_col_black_semi_transparent, 0);
	add_hud_text_item(hud_items_layout->target_car_x, hud_items_layout->target_car_y, get_text(text), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
}

// FUNCTION: 0x530bd0
void hud_draw_target_time(float time)
{
	HUD_GRAPHIC *graphic = get_hud_target_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];
	int milliseconds;
	int seconds;
	int minutes;

	hud_draw_formatted_texture_graphic(hud_items_layout->target_time_panel_x, hud_items_layout->target_time_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT,
		graphic, &hud_col_black_semi_transparent, 1);
	add_hud_text_item(hud_items_layout->target_time_label_x, hud_items_layout->target_time_label_y, get_text(0x310), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
	get_time_components_from_float_seconds(time, &minutes, &seconds, &milliseconds);
	safe_swprintf(buffer, TEXT_LENGTH, L"D>%02d:%02d<.%02d", minutes, seconds, milliseconds);
	add_hud_text_item(hud_items_layout->target_time_x, hud_items_layout->target_time_y, buffer, &hud_col_white, 1, 0, HUD_JUSTIFICATION_TOP_RIGHT, 1);
}

// FUNCTION: 0x530ca0
void hud_draw_combo(int number_of_cars)
{
	HUD_GRAPHIC *graphic = get_hud_boost_panel_graphic();
	wchar_t buffer[TEXT_LENGTH];

	hud_draw_formatted_texture_graphic(hud_items_layout->boosts_panel_x, hud_items_layout->boosts_panel_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT,
		graphic, &hud_col_black_semi_transparent, 0);
	add_hud_text_item(115.0f, hud_items_layout->boosts_panel_y + 3.0f, get_text(0x323), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
	add_hud_text_item(115.0f, hud_items_layout->boosts_panel_y + 18.0f, get_text(0x324), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
	safe_swprintf(buffer, TEXT_LENGTH, L"D>%d", number_of_cars);
	add_hud_text_item(115.0f, hud_items_layout->boosts_panel_y + 37.0f, buffer, &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_RIGHT, 1);
}

// FUNCTION: 0x530d90
void hud_draw_clip_text(int text)
{
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();

	hud_draw_formatted_texture_graphic(hud_items_layout->small_position_panel_x, hud_items_layout->small_position_y + 34.0f, 0.0f, 0, 0.0f, 0.0f,
		HUD_JUSTIFICATION_TOP_LEFT_MIRRORED,
		graphic, &hud_col_black_semi_transparent, 0);
	add_hud_text_item(hud_items_layout->small_position_x, hud_items_layout->small_position_y + 34.0f, get_text(text), &hud_col_white, 2, 0, HUD_JUSTIFICATION_TOP_LEFT, 0);
}

// FUNCTION: 0x530e10
void hud_draw_player_finished(int player, int position)
{
	wchar_t buffer[TEXT_LENGTH];
	float text_x;
	float text_y;
	float x1;
	float y1;
	float x2;
	float y2;

	safe_swprintf(buffer, TEXT_LENGTH, L"%s - %d", get_text(0x201), position);
	switch (position)
	{
		case 1:
			safe_wcscat(buffer, TEXT_LENGTH, get_text(0x2cd));
			break;
		case 2:
			safe_wcscat(buffer, TEXT_LENGTH, get_text(0x2cb));
			break;
		case 3:
			safe_wcscat(buffer, TEXT_LENGTH, get_text(0x2cc));
			break;
		default:
			safe_wcscat(buffer, TEXT_LENGTH, get_text(0x2ce));
			break;
	}
	if (get_hud_widescreen_flag())
	{
		text_y = 240.0f;
		y1 = 230.0f;
		y2 = 250.0f;
		if (player == 0)
		{
			text_x = 160.0f;
			x1 = 0.0f;
			x2 = 320.0f;
		}
		else
		{
			text_x = 480.0f;
			x1 = 320.0f;
			x2 = 640.0f;
		}
	}
	else
	{
		text_x = 320.0f;
		x1 = 0.0f;
		x2 = 640.0f;
		if (player == 0)
		{
			text_y = 120.0f;
			y1 = 110.0f;
			y2 = 130.0f;
		}
		else
		{
			text_y = 360.0f;
			y1 = 350.0f;
			y2 = 370.0f;
		}
	}
	add_hud_text_item(text_x, text_y, buffer, &hud_col_white, 3, 0, HUD_JUSTIFICATION_CENTRE, 0);
	hud_draw_filled_box(x1, y1, x2, y2, hud_col_black_semi_transparent);
}

// FUNCTION: 0x530f70
void hud_show_elimination_cars_left(ENTITY **cars, int number_of_cars)
{
	float text_x;
	int loop;
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();
	int number_left = number_of_cars > 2 ? number_of_cars - 2 : number_of_cars - 1;
	float x;

	text_x = hud_items_layout->cars_left_x;
	x = hud_items_layout->cars_left_panel_x;
	for (loop = 0; loop < number_of_cars; loop++)
	{
		float offset;
		float height = loop * ROW_HEIGHT;
		float y;
		HUD_ITEM *next;
		DATABASE_CAR *car;
		HUD_ITEM *next_text;
		HUD_ITEM *text_item;
		float text_y = hud_items_layout->cars_left_y + height;
		HUD_ITEM *item;

		y = hud_items_layout->cars_left_panel_y + height;
		car = ((CAR_ENTITY *)cars[loop]->data)->car_data;
		offset = -graphic->virtual_width - graphic->virtual_width * ROW_OFFSET * loop;
		item = add_hud_graphic(x, y, graphic, hud_col_black_semi_transparent, HUD_JUSTIFICATION_TOP_LEFT_MIRRORED, ITEM_TIME);
		set_hud_item_start_offset(item, offset, 0.0f);
		set_hud_item_fade(item, 0, 0);
		set_hud_item_widescreen(item, 0);
		if (loop == 0)
			set_hud_item_sound_effect(item, 0xe);
		offset += hud_items_layout->cars_left_x;
		text_item = add_hud_text(text_x, text_y, get_text(car->short_text_enum), 2, hud_col_white, HUD_JUSTIFICATION_TOP_LEFT, ITEM_TIME);
		set_hud_item_start_offset(text_item, offset, 0.0f);
		set_hud_item_fade(text_item, 0, 0);
		set_hud_item_widescreen(text_item, 0);
		next = add_next_hud_item(item, 3.0f);
		if (loop >= number_left)
			set_hud_item_flash_colours(next, hud_col_red, overlay_colour_gold);
		next_text = add_next_hud_item(text_item, 3.0f);
		if (loop >= number_left)
			next_text->colour = hud_col_black;
		if (loop < number_left)
		{
			next = add_next_hud_item(next, 2.0f);
			set_hud_item_fade(next, 0, 1);
			if (loop == 0)
				set_hud_item_sound_effect(next, 0xe);
			next_text = add_next_hud_item(next_text, 2.0f);
			set_hud_item_fade(next, 0, 1);		/* sic: not next_text */
		}
		else
		{
			next = add_next_hud_item(next, 0.25f);
			set_hud_item_start_offset(next, graphic->virtual_width, 0.0f);
			next->x = -graphic->virtual_width;
			next_text = add_next_hud_item(next_text, 0.25f);
			set_hud_item_start_offset(next_text, graphic->virtual_width, 0.0f);
			next_text->colour = hud_col_white;
			next_text->x = text_x - graphic->virtual_width;
		}
	}
}

// FUNCTION: 0x5311d0
void hud_show_elimination_cars_right(ENTITY **cars, int number_of_cars)
{
	int loop;
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();
	int number_left;

	if (number_of_cars > 2)
		number_left = number_of_cars - 2;
	else
		number_left = number_of_cars - 1;
	for (loop = 0; loop < number_of_cars; loop++)
	{
		float offset;
		float height = loop * ROW_HEIGHT;
		float y;
		float text_y;
		HUD_ITEM *item;
		HUD_ITEM *next_text;
		DATABASE_CAR *car;
		HUD_ITEM *next;
		HUD_ITEM *text_item;

		offset = graphic->virtual_width + graphic->virtual_width * ROW_OFFSET * loop;
		text_y = hud_items_layout->cars_left_y + height;
		y = hud_items_layout->cars_left_panel_y + height;
		car = ((CAR_ENTITY *)cars[loop]->data)->car_data;
		item = add_hud_graphic(640.0f, y, graphic, hud_col_black_semi_transparent, HUD_JUSTIFICATION_TOP_RIGHT, ITEM_TIME);
		set_hud_item_start_offset(item, offset, 0.0f);
		set_hud_item_fade(item, 0, 0);
		set_hud_item_widescreen(item, 0);
		if (loop == 0)
			set_hud_item_sound_effect(item, 0xe);
		offset += 36.0f;
		text_item = add_hud_text(604.0f, text_y, get_text(car->short_text_enum), 2, hud_col_white, HUD_JUSTIFICATION_TOP_RIGHT, ITEM_TIME);
		set_hud_item_start_offset(text_item, offset, 0.0f);
		set_hud_item_fade(text_item, 0, 0);
		set_hud_item_widescreen(text_item, 0);
		next = add_next_hud_item(item, 3.0f);
		if (loop >= number_left)
			set_hud_item_flash_colours(next, hud_col_red, overlay_colour_gold);
		next_text = add_next_hud_item(text_item, 3.0f);
		if (loop >= number_left)
			next_text->colour = hud_col_black;
		if (loop < number_left)
		{
			next = add_next_hud_item(next, 2.0f);
			set_hud_item_fade(next, 0, 1);
			if (loop == 0)
				set_hud_item_sound_effect(next, 0xe);
			next_text = add_next_hud_item(next_text, 2.0f);
			set_hud_item_fade(next, 0, 1);		/* sic: not next_text */
		}
		else
		{
			next = add_next_hud_item(next, 0.25f);
			set_hud_item_start_offset(next, -graphic->virtual_width, 0.0f);
			next->x = graphic->virtual_width + 640.0f;
			next_text = add_next_hud_item(next_text, 0.25f);
			set_hud_item_start_offset(next_text, -graphic->virtual_width, 0.0f);
			next_text->colour = hud_col_white;
			next_text->x = graphic->virtual_width + 604.0f;
		}
	}
}

// FUNCTION: 0x531430
void hud_show_duel_cars(ENTITY **cars, int number_of_cars)
{
	float text_x;
	float row;
	int loop;
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();

	for (loop = 0; loop < number_of_cars; loop++)
	{
		HUD_ITEM *next_text;
		float spacing;
		float text_y;
		HUD_ITEM *next;
		DATABASE_CAR *car;
		float x;
		HUD_ITEM *item;
		float distance;
		HUD_ITEM *text_item;
		float y;

		row = (float)loop;
		text_y = hud_items_layout->cars_left_y + row * ROW_HEIGHT;
		y = hud_items_layout->cars_left_panel_y + row * ROW_HEIGHT;
		car = ((CAR_ENTITY *)cars[loop]->data)->car_data;
		spacing = graphic->virtual_width * ROW_OFFSET * row;
		x = -graphic->virtual_width - spacing;
		item = add_hud_graphic(x, y, graphic, hud_col_black_semi_transparent, HUD_JUSTIFICATION_TOP_LEFT_MIRRORED, ITEM_TIME);
		set_hud_item_movement(item, -x, 0.0f);
		set_hud_item_fade(item, 0, 0);
		set_hud_item_widescreen(item, 0);
		if (loop == 0)
		{
			set_hud_item_sound_effect(item, 0xe);
			if (number_of_cars > 2)
				set_hud_item_speech(item, 0x4f, 0);
			else
				set_hud_item_speech(item, 0x4e, 0);
		}
		text_x = x + hud_items_layout->cars_left_x;
		text_item = add_hud_text(text_x, text_y, get_text(car->short_text_enum), 2, hud_col_white, HUD_JUSTIFICATION_TOP_LEFT, ITEM_TIME);
		set_hud_item_movement(text_item, -x, 0.0f);
		set_hud_item_fade(text_item, 0, 0);
		set_hud_item_widescreen(text_item, 0);
		next = add_next_hud_item(item, 3.0f);
		if (loop > 0)
			set_hud_item_flash_colours(next, hud_col_red, overlay_colour_gold);
		next_text = add_next_hud_item(text_item, 3.0f);
		if (loop > 0)
			next_text->colour = hud_col_black;
		if (loop == 0)
		{
			next = add_next_hud_item(next, 0.25f);
			set_hud_item_sound_effect(next, 0xe);
			next_text = add_next_hud_item(next_text, 0.25f);
		}
		else
		{
			next = add_next_hud_item(next, 0.25f);
			set_hud_item_movement(next, -graphic->virtual_width, 0.0f);
			next_text = add_next_hud_item(next_text, 0.25f);
			set_hud_item_movement(next_text, -graphic->virtual_width, 0.0f);
			next_text->colour = hud_col_white;
		}
		if (loop == 0)
		{
			distance = number_of_cars * ROW_HEIGHT;
			next = add_next_hud_item(next, 0.25f);
			set_hud_item_movement(next, 0.0f, distance);
			set_hud_item_finished_function(next, show_duel_opponents);
			next_text = add_next_hud_item(next_text, 0.25f);
			set_hud_item_movement(next_text, 0.0f, distance);
		}
		else
		{
			next = add_next_hud_item(next, 0.25f);
			next_text = add_next_hud_item(next_text, 0.25f);
		}
		if (loop == 0)
		{
			set_hud_item_fade(add_next_hud_item(next, 3.33333f), 0, 1);
			set_hud_item_fade(add_next_hud_item(next_text, 3.33333f), 0, 1);
		}
	}
}

// FUNCTION: 0x531730
void hud_show_duel_opponents(ENTITY **cars, int number_of_cars)
{
	float text_x;
	HUD_ITEM *item;
	float height;
	float spacing;
	int loop;
	HUD_GRAPHIC *graphic = get_hud_clip_panel_graphic();

	for (loop = 0; loop < number_of_cars; loop++)
	{
		float y;
		HUD_ITEM *next_text;
		HUD_ITEM *text_item;
		HUD_ITEM *next;
		DATABASE_CAR *car;
		float x;
		float text_y;

		height = loop * ROW_HEIGHT;
		text_y = hud_items_layout->cars_left_y + height;
		y = hud_items_layout->cars_left_panel_y + height;
		car = ((CAR_ENTITY *)cars[loop]->data)->car_data;
		spacing = graphic->virtual_width * ROW_OFFSET * loop;
		x = -graphic->virtual_width - spacing;
		item = add_hud_graphic(x, y, graphic, hud_col_black_semi_transparent, HUD_JUSTIFICATION_TOP_LEFT_MIRRORED, ITEM_TIME);
		set_hud_item_movement(item, -x, 0.0f);
		set_hud_item_fade(item, 0, 0);
		set_hud_item_widescreen(item, 0);
		if (loop == 0)
		{
			set_hud_item_sound_effect(item, 0xe);
			set_hud_item_speech(item, 0x4d, 0);
		}
		text_x = x + hud_items_layout->cars_left_x;
		text_item = add_hud_text(text_x, text_y, get_text(car->short_text_enum), 2, hud_col_white, HUD_JUSTIFICATION_TOP_LEFT, ITEM_TIME);
		set_hud_item_movement(text_item, -x, 0.0f);
		set_hud_item_fade(text_item, 0, 0);
		set_hud_item_widescreen(text_item, 0);
		next = add_next_hud_item(item, 3.0f);
		set_hud_item_flash_colours(next, hud_col_green, overlay_colour_gold);
		set_hud_item_fade(next, 0, 1);
		next_text = add_next_hud_item(text_item, 3.0f);
		next_text->colour = hud_col_black;
		set_hud_item_fade(next, 0, 1);		/* sic: not next_text */
	}
}

/* 3, 2, 1, go: each drops in from above, bounces and fades away */
// FUNCTION: 0x5318f0
void hud_show_countdown(void)
{
	HUD_GRAPHIC *graphics = get_hud_start_graphics();
	HUD_ITEM *item;

	load_application_countdown_speech();
	item = add_hud_graphic(COUNTDOWN_X, COUNTDOWN_Y, &graphics[3], overlay_colour_gold, HUD_JUSTIFICATION_BOTTOM_CENTRE, 0.15f);
	set_hud_item_start_offset(item, 0.0f, -300.0f);
	set_hud_item_fade(item, 0, 0);
	set_hud_item_speech(item, 0x68, 1);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, 290.0f);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.0f, -0.75f);
	set_hud_item_start_offset(item, 0.0f, -30.0f);
	set_hud_item_sound_effect(item, 6);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 0.25f, 1.0f);
	set_hud_item_start_offset(item, 0.0f, 30.0f);
	set_hud_item_sound_effect(item, 6);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.25f, -0.25f);
	item = add_next_hud_item(item, 0.6f);
	set_hud_item_fade(item, 0, 1);
	item = add_next_hud_item(item, 0.15f);
	set_hud_item_graphic(item, &graphics[2]);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_start_offset(item, 0.0f, -300.0f);
	set_hud_item_fade(item, 0, 0);
	set_hud_item_speech(item, 0x69, 1);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, 290.0f);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.0f, -0.75f);
	set_hud_item_start_offset(item, 0.0f, -30.0f);
	set_hud_item_sound_effect(item, 6);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 0.25f, 1.0f);
	set_hud_item_start_offset(item, 0.0f, 30.0f);
	set_hud_item_sound_effect(item, 6);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.25f, -0.25f);
	item = add_next_hud_item(item, 0.6f);
	set_hud_item_fade(item, 0, 1);
	item = add_next_hud_item(item, 0.15f);
	set_hud_item_graphic(item, &graphics[1]);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_start_offset(item, 0.0f, -300.0f);
	set_hud_item_fade(item, 0, 0);
	set_hud_item_speech(item, 0x67, 1);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, 290.0f);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.0f, -0.75f);
	set_hud_item_start_offset(item, 0.0f, -30.0f);
	set_hud_item_sound_effect(item, 6);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 0.25f, 1.0f);
	set_hud_item_start_offset(item, 0.0f, 30.0f);
	set_hud_item_sound_effect(item, 6);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.25f, -0.25f);
	item = add_next_hud_item(item, 0.6f);
	set_hud_item_fade(item, 0, 1);
	item = add_next_hud_item(item, 0.15f);
	set_hud_item_graphic(item, &graphics[0]);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_start_offset(item, 0.0f, -300.0f);
	set_hud_item_fade(item, 0, 0);
	set_hud_item_speech(item, 0x66, 1);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, 290.0f);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.0f, -0.75f);
	set_hud_item_start_offset(item, 0.0f, -30.0f);
	set_hud_item_sound_effect(item, 6);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 0.25f, 1.0f);
	set_hud_item_start_offset(item, 0.0f, 30.0f);
	set_hud_item_sound_effect(item, 7);
	set_hud_item_finished_function(item, release_session_cars);
	item = add_next_hud_item(item, 0.05f);
	set_hud_item_position(item, COUNTDOWN_X, COUNTDOWN_Y);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.25f, -0.25f);
	item = add_next_hud_item(item, 0.6f);
	set_hud_item_fade(item, 0, 1);
}

// FUNCTION: 0x531df0
void hud_show_bonus(wchar_t *text, void (*function)(void))
{
	HUD_GRAPHIC *graphic = get_hud_bonus_panel_graphic();
	HUD_ITEM *item = add_hud_graphic(320.0f, 105.0f, graphic, hud_col_black_semi_transparent, HUD_JUSTIFICATION_BOTTOM_CENTRE, ITEM_TIME);
	HUD_ITEM *text_item;

	set_hud_item_start_offset(item, 0.0f, -105.0f);
	set_hud_item_fade(item, 0, 0);
	set_hud_item_widescreen(item, 0);
	text_item = add_hud_text(320.0f, 60.0f, text, 3, hud_col_white, HUD_JUSTIFICATION_CENTRE, ITEM_TIME);
	set_hud_item_start_offset(text_item, 0.0f, -105.0f);
	set_hud_item_fade(text_item, 0, 0);
	item = add_next_hud_item(item, 0.1f);
	set_hud_item_position(item, 320.0f, 95.0f);
	set_hud_item_start_offset(item, 0.0f, 10.0f);
	set_hud_item_finished_function(item, function);
	text_item = add_next_hud_item(text_item, 0.1f);
	set_hud_item_position(text_item, 320.0f, 50.0f);
	set_hud_item_start_offset(text_item, 0.0f, 10.0f);
	item = add_next_hud_item(item, 5.0f);
	text_item = add_next_hud_item(text_item, 5.0f);
	set_hud_item_flash_colours(text_item, hud_col_white, overlay_colour_gold);
	item = add_next_hud_item(item, 0.1f);
	set_hud_item_position(item, 320.0f, 105.0f);
	set_hud_item_start_offset(item, 0.0f, -10.0f);
	text_item = add_next_hud_item(text_item, 0.1f);
	set_hud_item_position(text_item, 320.0f, 60.0f);
	set_hud_item_start_offset(text_item, 0.0f, -10.0f);
	item = add_next_hud_item(item, 0.33f);
	set_hud_item_position(item, 320.0f, 0.0f);
	set_hud_item_start_offset(item, 0.0f, 105.0f);
	text_item = add_next_hud_item(text_item, 0.33f);
	set_hud_item_position(text_item, 320.0f, -45.0f);
	set_hud_item_start_offset(text_item, 0.0f, 105.0f);
}

// FUNCTION: 0x531fb0
void hud_show_overtake_bonus_time(void)
{
	wchar_t buffer[BONUS_TEXT_LENGTH];

	add_hud_text(320.0f, 70.0f, get_text(0x321), 2, hud_col_light_blue, HUD_JUSTIFICATION_CENTRE, 5.0f);
	safe_swprintf(buffer, BONUS_TEXT_LENGTH, L"+%d ", 5);
	safe_wcscat(buffer, BONUS_TEXT_LENGTH, get_text(0x322));
	add_hud_text(320.0f, 85.0f, buffer, 2, hud_col_white, HUD_JUSTIFICATION_CENTRE, 5.0f);
}

// FUNCTION: 0x532050
void hud_show_driving_skills_bonus_time(void)
{
	wchar_t buffer[BONUS_TEXT_LENGTH];

	add_hud_text(320.0f, 70.0f, get_text(0x32b), 2, hud_col_light_blue, HUD_JUSTIFICATION_CENTRE, 5.0f);
	safe_swprintf(buffer, BONUS_TEXT_LENGTH, L"+%d ", 3);
	safe_wcscat(buffer, BONUS_TEXT_LENGTH, get_text(0x322));
	add_hud_text(320.0f, 85.0f, buffer, 2, hud_col_white, HUD_JUSTIFICATION_CENTRE, 5.0f);
}

// FUNCTION: 0x5320f0
void hud_show_message(wchar_t *text)
{
	HUD_GRAPHIC *graphic = get_hud_colour_panel_graphic();
	HUD_ITEM *item;
	HUD_ITEM *text_item;
	float scale = 1.0f;
	float length;
	float x;
	float y;
	float text_y;

	set_font_type(2);
	length = get_font_string_length(text);
	if (graphic->width > 0.0f)
		scale = length / (graphic->width * 0.78f) + 0.05f;
	x = hud_items_layout->message_x;
	y = hud_items_layout->message_panel_y;
	text_y = hud_items_layout->message_y;
	if (get_gameflow_gameplay_type() == 6 || get_gameflow_gameplay_type() == 8)
	{
		y += 50.0f;
		text_y += 50.0f;
	}
	item = add_hud_graphic(x, y, graphic, hud_col_black_semi_transparent, HUD_JUSTIFICATION_CENTRE, 0.25f);
	set_hud_item_scale(item, HUD_SCALE_X, 0.0f, scale);
	set_hud_item_scale(item, HUD_SCALE_Y, 0.0f, 1.0f);
	set_hud_item_fade(item, 1, 0);
	set_hud_item_widescreen(item, 0);
	text_item = add_hud_text(x, text_y, text, 2, hud_col_white, HUD_JUSTIFICATION_CENTRE, 0.25f);
	set_hud_item_scale(text_item, HUD_SCALE_X | HUD_SCALE_Y, 0.0f, 1.0f);
	set_hud_item_fade(text_item, 1, 0);
	item = add_next_hud_item(item, 1.5f);
	set_hud_item_scale(item, HUD_SCALE_X, scale, 0.0f);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.0f, 0.0f);
	set_hud_item_fade(item, 0, 0);
	text_item = add_next_hud_item(text_item, 1.5f);
	set_hud_item_fade(text_item, 0, 0);
	item = add_next_hud_item(item, 0.25f);
	set_hud_item_scale(item, HUD_SCALE_X, scale, -scale);
	set_hud_item_scale(item, HUD_SCALE_Y, 1.0f, -1.0f);
	set_hud_item_fade(item, 0, 1);
	text_item = add_next_hud_item(text_item, 0.25f);
	set_hud_item_scale(text_item, HUD_SCALE_X | HUD_SCALE_Y, 1.0f, -1.0f);
	set_hud_item_fade(text_item, 0, 1);
}

// FUNCTION: 0x532310
void hud_show_two_messages(wchar_t *text1, wchar_t *text2)
{
	HUD_GRAPHIC *graphic = get_hud_colour_panel_graphic();
	HUD_ITEM *item;
	HUD_ITEM *text_item1;
	HUD_ITEM *text_item2;
	float scale = 1.0f;
	float height;
	float length;
	float x;
	float y;
	float text_y;

	set_font_type(2);
	length = MAX(get_font_string_length(text1), get_font_string_length(text2));
	if (graphic->width > 0.0f)
		scale = length / (graphic->width * 0.78f) + 0.05f;
	height = 1.5f;
	x = hud_items_layout->message_x;
	y = hud_items_layout->message_panel_y;
	text_y = hud_items_layout->message_y;
	if (get_gameflow_gameplay_type() == 6)
	{
		y += 60.0f;
		text_y += 60.0f;
	}
	item = add_hud_graphic(x, y, graphic, hud_col_black_semi_transparent, HUD_JUSTIFICATION_CENTRE, 0.25f);
	set_hud_item_scale(item, HUD_SCALE_X, 0.0f, scale);
	set_hud_item_scale(item, HUD_SCALE_Y, 0.0f, height);
	set_hud_item_fade(item, 1, 0);
	set_hud_item_widescreen(item, 0);
	text_item1 = add_hud_text(x, text_y, text1, 2, hud_col_white, HUD_JUSTIFICATION_BOTTOM_CENTRE, 0.25f);
	set_hud_item_scale(text_item1, HUD_SCALE_X | HUD_SCALE_Y, 0.0f, 1.0f);
	set_hud_item_fade(text_item1, 1, 0);
	text_item2 = add_hud_text(x, text_y, text2, 2, hud_col_white, HUD_JUSTIFICATION_TOP_CENTRE, 0.25f);
	set_hud_item_scale(text_item2, HUD_SCALE_X | HUD_SCALE_Y, 0.0f, 1.0f);
	set_hud_item_fade(text_item2, 1, 0);
	item = add_next_hud_item(item, 1.5f);
	set_hud_item_scale(item, HUD_SCALE_X, scale, 0.0f);
	set_hud_item_scale(item, HUD_SCALE_Y, height, 0.0f);
	set_hud_item_fade(item, 0, 0);
	text_item1 = add_next_hud_item(text_item1, 1.5f);
	set_hud_item_fade(text_item1, 0, 0);
	text_item2 = add_next_hud_item(text_item2, 1.5f);
	set_hud_item_fade(text_item2, 0, 0);
	item = add_next_hud_item(item, 0.25f);
	set_hud_item_scale(item, HUD_SCALE_X, scale, -scale);
	set_hud_item_scale(item, HUD_SCALE_Y, height, -height);
	set_hud_item_fade(item, 0, 1);
	text_item1 = add_next_hud_item(text_item1, 0.25f);
	set_hud_item_scale(text_item1, HUD_SCALE_X | HUD_SCALE_Y, 1.0f, -1.0f);
	set_hud_item_fade(text_item1, 0, 1);
	text_item2 = add_next_hud_item(text_item2, 0.25f);
	set_hud_item_scale(text_item2, HUD_SCALE_X | HUD_SCALE_Y, 1.0f, -1.0f);
	set_hud_item_fade(text_item2, 0, 1);
}
