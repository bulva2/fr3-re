/* \fr3\source\ui\ui_funcs.c: what the game's screens have in common: the title and the menu bar, the arrows around a value, the
   colours of buttons, and the animation when a screen is left. Names from FR2 where it has them, the rest is ours. */

#include <stddef.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <wstring.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <fontsys.h>
#include <translat.h>
#include <app3d.h>
#include <ev_push.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_funcs.h>

#define PULSE_TIME_LENGTH 0.266667f

extern void *get_enter_graphic(void);
extern void *get_escape_graphic(void);
extern void draw_texture_graphic_alpha_test_virtual(float x1, float y1, float x2, float y2, int draw_type, int alpha, void *graphic, RGB_COLOUR colour);
extern void set_gameflow_pop_events_required(int x);
extern void reset_gameflow_previous_ui_modules(void);
extern void set_next_ui_module(int state);

void (*screen_animation_callback)(void) = NULL;
int screen_animation_active = 0;
UI_OBJECT *screen_animation_object = NULL;

// FUNCTION: 0x4a2980
void initialise_screen(UI_OBJECT *screen, int title, int show_ok_icon, int show_back_icon)
{
	UI_OBJECT *title_obj = get_ui_object(screen, L"TITLE");
	UI_OBJECT *menubar = get_ui_object(screen, L"MENUBAR");
	UI_OBJECT *back_icon_obj;
	UI_OBJECT *back_text_obj;

	if (menubar)
		initialise_menubar(menubar);

	back_icon_obj = get_ui_object(screen, L"BACK_ICON");
	back_text_obj = get_ui_object(screen, L"BACK_TEXT");
	set_menubar_icons_drawable(screen, show_ok_icon, show_back_icon);
	set_xbox_live_icon_drawable(screen, 0);
	fn_set_ui_object_texture_graphic[back_icon_obj->type](back_icon_obj, get_escape_graphic());
	fn_set_ui_object_text_enum[title_obj->type](title_obj, title);
	reset_time_values(title_obj);
	internal_set_button_colours(screen);
	set_screen_direction(screen, 1);
	reset_time_values(screen);
}

// FUNCTION: 0x4a2a30
void initialise_race_screen(UI_OBJECT *screen, int set_colours, int unused)
{
	UI_OBJECT *menubar;
	UI_OBJECT *back_icon_obj;
	UI_OBJECT *back_text_obj;

	fn_set_ui_object_notify_on[screen->type](screen, 3);
	menubar = get_ui_object(screen, L"MENUBAR");

	if (menubar)
		initialise_menubar(menubar);

	back_icon_obj = get_ui_object(screen, L"BACK_ICON");

	if (back_icon_obj)
		fn_set_ui_object_texture_graphic[back_icon_obj->type](back_icon_obj, get_escape_graphic());

	back_text_obj = get_ui_object(screen, L"BACK_TEXT");

	if (back_text_obj)
		fn_set_ui_object_text_enum[back_text_obj->type](back_text_obj, 680);

	if (set_colours)
		internal_set_button_colours(screen);

	set_screen_direction(screen, 1);
	reset_time_values(screen);
}

// FUNCTION: 0x4a2ad0
void initialise_overlay_screen(UI_OBJECT *screen, int unused_1, int unused_2)
{
	UI_OBJECT *menubar = get_ui_object(screen, L"MENUBAR");

	if (menubar)
		initialise_menubar(menubar);

	fn_set_ui_object_clear[screen->type](screen, 0);
	fn_set_ui_object_colour[screen->type](screen, 0, 0, 0, 0x40);
	internal_set_button_colours(screen);
	set_screen_direction(screen, 1);
	reset_time_values(screen);
}

// FUNCTION: 0x4a2b30
void initialise_menubar(UI_OBJECT *obj)
{
	UI_OBJECT *icon = get_ui_object(obj, L"MENUBAR_ICON");
	UI_OBJECT *pulse = get_ui_object(obj, L"MENUBAR_PULSE");
	UI_OBJECT *icon_2 = get_ui_object(obj, L"MENUBAR_ICON2");
	UI_OBJECT *pulse_2 = get_ui_object(obj, L"MENUBAR_PULSE2");
	void *graphic = get_enter_graphic();

	get_texture_graphic_from_filename("GRAPHICS\\GAME\\COMMON\\MENU_RNG.PSD");
	fn_set_ui_object_texture_graphic[icon->type](icon, graphic);

	if (icon_2)
		fn_set_ui_object_texture_graphic[icon_2->type](icon_2, graphic);

	fn_set_ui_object_colour_t_value_increment_type[pulse->type](pulse, 2);
	fn_set_ui_object_colour_time_length[pulse->type](pulse, PULSE_TIME_LENGTH);
	fn_set_ui_object_time_colour_function[pulse->type](pulse, menubar_pulse_function);

	if (pulse_2)
	{
		fn_set_ui_object_colour_t_value_increment_type[pulse_2->type](pulse_2, 2);
		fn_set_ui_object_colour_time_length[pulse_2->type](pulse_2, PULSE_TIME_LENGTH);
		fn_set_ui_object_time_colour_function[pulse_2->type](pulse_2, menubar_pulse_function);
	}

	fn_set_ui_object_virtual_x[obj->type](obj, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_virtual_y[obj->type](obj, fn_get_ui_object_y_end[obj->type](obj));
}

// FUNCTION: 0x4a2c60
void set_menubar_icons_drawable(UI_OBJECT *screen, int show_ok_icon, int show_back_icon)
{
	UI_OBJECT *icons = get_ui_object(screen, L"MENUBAR_ICONS");
	UI_OBJECT *back_icon_obj;
	UI_OBJECT *back_text_obj;

	if (icons)
		fn_set_ui_object_drawable[icons->type](icons, show_ok_icon);

	back_icon_obj = get_ui_object(screen, L"BACK_ICON");
	back_text_obj = get_ui_object(screen, L"BACK_TEXT");
	fn_set_ui_object_drawable[back_icon_obj->type](back_icon_obj, show_back_icon);
	fn_set_ui_object_drawable[back_text_obj->type](back_text_obj, show_back_icon);
}

// FUNCTION: 0x4a2cc0
void set_menubar_icons_drawable_2(UI_OBJECT *screen, int show_ok_icon, int show_back_icon)
{
	UI_OBJECT *icons = get_ui_object(screen, L"MENUBAR_ICONS");
	UI_OBJECT *back_icon_obj;
	UI_OBJECT *back_text_obj;

	if (icons)
		fn_set_ui_object_drawable[icons->type](icons, show_ok_icon);

	back_icon_obj = get_ui_object(screen, L"BACK_ICON");
	back_text_obj = get_ui_object(screen, L"BACK_TEXT");
	fn_set_ui_object_drawable[back_icon_obj->type](back_icon_obj, show_back_icon);
	fn_set_ui_object_drawable[back_text_obj->type](back_text_obj, show_back_icon);
}

// FUNCTION: 0x4a2d20
void set_xbox_live_icon_drawable(UI_OBJECT *screen, int drawable)
{
	UI_OBJECT *icon_obj = get_ui_object(screen, L"XBOX_LIVE_ICON");
	UI_OBJECT *text_obj = get_ui_object(screen, L"XBOX_LIVE_TEXT");

	if (icon_obj && text_obj)
	{
		fn_set_ui_object_drawable[icon_obj->type](icon_obj, drawable);
		fn_set_ui_object_drawable[text_obj->type](text_obj, drawable);
	}
}

// FUNCTION: 0x4a2d70
void internal_set_button_colours(UI_OBJECT *obj)
{
	UI_OBJECT *child = fn_get_ui_object_child[obj->type](obj);
	UI_OBJECT *next = fn_get_ui_object_next[obj->type](obj);

	if (obj && obj->type == UI_TYPE_BUTTON)
	{
		if (fn_get_ui_object_texture_graphic_enum[obj->type](obj))
		{
			float x = fn_get_ui_object_x_end[obj->type](obj);
			float y = fn_get_ui_object_y_end[obj->type](obj);
			float x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
			float y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);

			fn_set_ui_object_virtual_highlighted_x_start[obj->type](obj, x);
			fn_set_ui_object_virtual_highlighted_x_end[obj->type](obj, x);
			fn_set_ui_object_virtual_highlighted_y_start[obj->type](obj, y);
			fn_set_ui_object_virtual_highlighted_y_end[obj->type](obj, y);
			fn_set_ui_object_highlighted_x_size_start[obj->type](obj, x_size);
			fn_set_ui_object_highlighted_x_size_end[obj->type](obj, x_size);
			fn_set_ui_object_highlighted_y_size_start[obj->type](obj, y_size);
			fn_set_ui_object_highlighted_y_size_end[obj->type](obj, y_size);
		}

		fn_set_ui_object_font_type[obj->type](obj, 2);
		fn_set_ui_object_highlighted_font_type[obj->type](obj, 2);

		if (fn_get_ui_object_disabled[obj->type](obj))
			fn_set_ui_object_font_colour[obj->type](obj, ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
		else
		{
			fn_set_ui_object_font_colour[obj->type](obj, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
			fn_set_ui_object_highlighted_font_colour[obj->type](obj, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
		}

		reset_time_values(obj);
	}

	if (child)
		internal_set_button_colours(child);

	if (next)
		internal_set_button_colours(next);
}

// FUNCTION: 0x4a2f50
void move_menubar_to_object(UI_OBJECT *menubar, UI_OBJECT *obj)
{
	fn_set_ui_object_x_start[menubar->type](menubar, fn_get_ui_object_x_end[menubar->type](menubar));
	fn_set_ui_object_y_start[menubar->type](menubar, fn_get_ui_object_y_end[menubar->type](menubar));
	fn_set_ui_object_x_end[menubar->type](menubar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[menubar->type](menubar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(menubar);
}

// FUNCTION: 0x4a2fd0
void set_ui_object_in_sync_with_button(UI_OBJECT *target, UI_OBJECT *button)
{
	RGB_COLOUR col_start;
	RGB_COLOUR col_end;
	int font_type;

	if (button == get_ui_selected_object())
	{
		col_start = fn_get_ui_object_highlighted_font_colour_start[button->type](button);
		col_end = fn_get_ui_object_highlighted_font_colour_end[button->type](button);
		font_type = fn_get_ui_object_highlighted_font_type[button->type](button);
	}
	else
	{
		col_start = fn_get_ui_object_font_colour_start[button->type](button);
		col_end = fn_get_ui_object_font_colour_end[button->type](button);
		font_type = fn_get_ui_object_font_type[button->type](button);
	}

	fn_set_ui_object_colour_start[target->type](target, col_start.r, col_start.g, col_start.b, col_start.a);
	fn_set_ui_object_colour_end[target->type](target, col_end.r, col_end.g, col_end.b, col_end.a);
	fn_set_ui_object_font_colour_start[target->type](target, col_start.r, col_start.g, col_start.b, col_start.a);
	fn_set_ui_object_font_colour_end[target->type](target, col_end.r, col_end.g, col_end.b, col_end.a);
	fn_set_ui_object_font_type[target->type](target, font_type);
	fn_set_ui_object_colour_time_length[target->type](target, fn_get_ui_object_colour_time_length[button->type](button));
	fn_set_ui_object_colour_t_value_increment_type[target->type](target, fn_get_ui_object_colour_t_value_increment_type[button->type](button));
	fn_set_ui_object_colour_t_value[target->type](target, fn_get_ui_object_colour_t_value[button->type](button));
	fn_set_ui_object_colour_start_time[target->type](target, fn_get_ui_object_colour_start_time[button->type](button));
	fn_set_ui_object_animating_colour_flag[target->type](target, 1);
}

// FUNCTION: 0x4a3190
void reposition_arrows_around_text(UI_OBJECT *text_obj, UI_OBJECT *left_arrow, UI_OBJECT *right_arrow)
{
	wchar_t *text = fn_get_ui_object_text[text_obj->type](text_obj);
	float string_length;

	if (text == NULL)
	{
		int text_enum = fn_get_ui_object_text_enum[text_obj->type](text_obj);

		if (text_enum != 0)
			text = get_text(text_enum);
	}

	if (text)
	{
		if (get_ui_selected_object() == text_obj)
			set_font_type(fn_get_ui_object_highlighted_font_type[text_obj->type](text_obj));
		else
			set_font_type(fn_get_ui_object_font_type[text_obj->type](text_obj));

		string_length = get_font_string_length(text);
		if (fn_get_ui_object_text_justify[text_obj->type](text_obj) == 1)
		{
			float x;
			float left_x;
			float left_size;
			float left_px;
			float text_x;
			float left_width;
			float gap;
			float right_x;

			x = fn_get_ui_object_x_end[text_obj->type](text_obj);
			left_x = fn_get_ui_object_x_end[left_arrow->type](left_arrow);
			left_size = fn_get_ui_object_virtual_x_size[left_arrow->type](left_arrow);
			text_x = get_screen_width(main_screen) * x;
			text_x = (float)floor(text_x);
			text_x += 1.0f;
			left_px = get_screen_width(main_screen) * left_x;
			left_px = (float)floor(left_px);
			left_width = get_screen_width(main_screen) * left_size;
			left_width = (float)floor(left_width);
			gap = text_x - left_px;
			gap -= left_width;
			get_screen_width(main_screen);
			right_x = text_x + string_length + gap + 0.05f;
			fn_set_ui_object_virtual_x[right_arrow->type](right_arrow, right_x / get_screen_width(main_screen));
		}
		else
		{
			float arrow_size;
			float centre_offset;

			arrow_size = fn_get_ui_object_virtual_x_size[right_arrow->type](right_arrow);
			centre_offset = string_length * 0.5f;
			centre_offset = centre_offset / get_screen_width(main_screen);
			centre_offset += arrow_size * 0.3f;
			fn_set_ui_object_virtual_x[left_arrow->type](left_arrow, 0.5f - centre_offset - arrow_size);
			fn_set_ui_object_virtual_x[right_arrow->type](right_arrow, centre_offset + 0.5f);
		}
	}
}

// FUNCTION: 0x4a33a0
void reposition_arrows_around_object(UI_OBJECT *obj, UI_OBJECT *left_arrow, UI_OBJECT *right_arrow, int gap)
{
	float x_size;
	float p;
	int width;
	float x;
	float edge;
	float right_x;
	float left_x;
	float left_edge;

	width = get_screen_width(main_screen);
	x_size = fn_get_ui_object_x_size[obj->type](obj);
	p = fn_get_ui_object_x_end[obj->type](obj);
	x = p * width;
	x = (float)floor(x);
	left_edge = x - fn_get_ui_object_x_size[left_arrow->type](left_arrow) - (float)gap;
	left_x = left_edge * (1.0f / (float)width);
	fn_set_ui_object_virtual_x[left_arrow->type](left_arrow, left_x);
	edge = x + x_size;
	right_x = (edge + (float)gap) * (1.0f / (float)width);
	fn_set_ui_object_virtual_x[right_arrow->type](right_arrow, right_x);
}

// FUNCTION: 0x4a3450
void change_draw_order_to_draw_last(UI_OBJECT *obj)
{
	UI_OBJECT *parent = fn_get_ui_object_parent[obj->type](obj);

	delete_ui_object_from_parents_list(obj);
	insert_ui_object_into_parents_list(obj, parent, search_ui_object_for_last_child(parent));
}

// FUNCTION: 0x4a3480
void position_ui_object_centred_on_another_ui_object(UI_OBJECT *move_object, UI_OBJECT *centre_object)
{
	float new_x;
	float new_y;
	float centre_x;
	float centre_y;

	centre_x = fn_get_ui_object_virtual_x[centre_object->type](centre_object) + fn_get_ui_object_virtual_x_size[centre_object->type](centre_object) * 0.5f;
	centre_y = fn_get_ui_object_virtual_y[centre_object->type](centre_object) + fn_get_ui_object_virtual_y_size[centre_object->type](centre_object) * 0.5f;
	new_x = centre_x - fn_get_ui_object_virtual_x_size[move_object->type](move_object) * 0.5f;
	new_y = centre_y - fn_get_ui_object_virtual_y_size[move_object->type](move_object) * 0.5f;

	fn_set_ui_object_virtual_x[move_object->type](move_object, new_x);
	fn_set_ui_object_virtual_y[move_object->type](move_object, new_y);
}

// FUNCTION: 0x4a3530
void copy_ui_object_size_and_position_with_scale(UI_OBJECT *target_object, UI_OBJECT *source_object, float x_scale, float y_scale)
{
	float source_width_start = fn_get_ui_object_highlighted_x_size_start[source_object->type](source_object);
	float source_width_end = fn_get_ui_object_highlighted_x_size_end[source_object->type](source_object);
	float source_height_start = fn_get_ui_object_highlighted_y_size_start[source_object->type](source_object);
	float source_height_end = fn_get_ui_object_highlighted_y_size_end[source_object->type](source_object);
	float extra_width_start = source_width_start * x_scale;
	float extra_width_end = source_width_end * x_scale;
	float extra_height_start = source_height_start * y_scale;
	float extra_height_end = source_height_end * y_scale;

	fn_set_ui_object_x_start[target_object->type](target_object, fn_get_ui_object_highlighted_x_start[source_object->type](source_object) - extra_width_start * 0.5f);
	fn_set_ui_object_x_end[target_object->type](target_object, fn_get_ui_object_highlighted_x_end[source_object->type](source_object) - extra_width_end * 0.5f);
	fn_set_ui_object_y_start[target_object->type](target_object, fn_get_ui_object_highlighted_y_start[source_object->type](source_object) - extra_height_start * 0.5f);
	fn_set_ui_object_y_end[target_object->type](target_object, fn_get_ui_object_highlighted_y_end[source_object->type](source_object) - extra_height_end * 0.5f);
	fn_set_ui_object_x_size_start[target_object->type](target_object, source_width_start + extra_width_start);
	fn_set_ui_object_x_size_end[target_object->type](target_object, source_width_end + extra_width_end);
	fn_set_ui_object_y_size_start[target_object->type](target_object, source_height_start + extra_height_start);
	fn_set_ui_object_y_size_end[target_object->type](target_object, source_height_end + extra_height_end);
}

// FUNCTION: 0x4a36a0
void initialise_help_bar_system(UI_OBJECT *screen, int text_enum)
{
}

// FUNCTION: 0x4a36b0
void start_screen_select_animation(UI_OBJECT *screen)
{
	UI_OBJECT *title = get_ui_object(screen, L"TITLE");
	UI_OBJECT *selected = get_ui_selected_object();
	UI_OBJECT *menubar = get_ui_object(screen, L"MENUBAR");
	UI_OBJECT *pulse = get_ui_object(screen, L"MENUBAR_PULSE");
	UI_OBJECT *pulse_2 = get_ui_object(screen, L"MENUBAR_PULSE2");

	push_events(consume_events, "Consume Events");
	fn_set_ui_object_state[selected->type](selected, 0);
	set_screen_direction(screen, 0);

	if (pulse)
	{
		fn_set_ui_object_colour_t_value_increment_type[pulse->type](pulse, 0);
		fn_set_ui_object_colour_time_length[pulse->type](pulse, fn_get_ui_object_colour_time_length[menubar->type](menubar));
		fn_set_ui_object_time_colour_function[pulse->type](pulse, NULL);
		fn_set_ui_object_colour_start[pulse->type](pulse, 255, 255, 255, 128);
		fn_set_ui_object_colour_end[pulse->type](pulse, 255, 255, 255, 0);
		reset_colour_time_values(pulse);
	}

	if (pulse_2)
	{
		fn_set_ui_object_colour_t_value_increment_type[pulse_2->type](pulse_2, 0);
		fn_set_ui_object_colour_time_length[pulse_2->type](pulse_2, fn_get_ui_object_colour_time_length[menubar->type](menubar));
		fn_set_ui_object_time_colour_function[pulse_2->type](pulse_2, NULL);
		fn_set_ui_object_colour_start[pulse_2->type](pulse_2, 255, 255, 255, 128);
		fn_set_ui_object_colour_end[pulse_2->type](pulse_2, 255, 255, 255, 0);
		reset_colour_time_values(pulse_2);
	}

	fn_set_ui_object_time_colour_function[selected->type](selected, selected_button_flash_function);
	fn_set_ui_object_colour_t_value_increment_type[selected->type](selected, 2);
	fn_set_ui_object_colour_time_length[selected->type](selected, 0.025f);
	fn_set_ui_object_colour_offset_time[selected->type](selected, 0.0f);
	reset_colour_time_values(selected);
	set_ui_object_time_function(title, screen_left_function);
	set_screen_animation(1, title);
}

// FUNCTION: 0x4a38a0
void start_screen_back_animation(UI_OBJECT *screen, int animate)
{
	UI_OBJECT *selected = get_ui_selected_object();

	push_events(consume_events, "Consume Events");
	fn_set_ui_object_state[selected->type](selected, 0);

	if (animate)
	{
		set_screen_direction(screen, 0);
		set_ui_object_time_function(screen, screen_animation_finished_function);
		set_screen_animation(1, screen);
	}
	else
		screen_animation_finished_function(screen, 0);
}

// FUNCTION: 0x4a3910
void set_screen_animation(int active, UI_OBJECT *obj)
{
	screen_animation_active = active;
	screen_animation_object = obj;
}

// FUNCTION: 0x4a3920
int get_screen_animation_active(void)
{
	return screen_animation_active;
}

// FUNCTION: 0x4a3930
UI_OBJECT *get_screen_animation_object(void)
{
	return screen_animation_object;
}

// FUNCTION: 0x4a3940
void cancel_screen_animation(void)
{
	if (get_screen_animation_active())
	{
		UI_OBJECT *obj = get_screen_animation_object();

		set_ui_object_time_function(obj, NULL);
		fn_set_ui_object_time_colour_function[obj->type](obj, NULL);
		set_screen_animation(0, NULL);
		set_gameflow_pop_events_required(0);
	}
}

// FUNCTION: 0x4a3980
void consume_events(void)
{
}

// FUNCTION: 0x4a3990
void set_screen_direction(UI_OBJECT *obj, int forwards)
{
	UI_OBJECT *child = fn_get_ui_object_child[obj->type](obj);
	UI_OBJECT *next = fn_get_ui_object_next[obj->type](obj);
	wchar_t *id = fn_get_ui_object_id[obj->type](obj);

	if (obj)
	{
		if (obj != get_ui_selected_object() || forwards)
		{
			if (id && !wcscmp(id, L"MENUBAR"))
			{
				if (forwards)
					fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, 0);
				else
					fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, 1);

				reset_colour_time_values(obj);
			}
			else
			{
				int type = fn_get_ui_object_position_t_value_increment_type[obj->type](obj);

				if (type == 0 || type == 1)
				{
					if (forwards)
						set_ui_object_t_value_increment_type(obj, 0);
					else
						set_ui_object_t_value_increment_type(obj, 1);
				}

				internal_reset_time_values(obj);
			}
		}
	}

	if (child)
		set_screen_direction(child, forwards);

	if (next)
		set_screen_direction(next, forwards);
}

// FUNCTION: 0x4a3a80
void selected_button_flash_function(UI_OBJECT *obj, int arg)
{
	RGB_COLOUR colour = fn_get_ui_object_highlighted_font_colour[obj->type](obj);

	if (colour.r == ui_red_text_colour.r && colour.g == ui_red_text_colour.g && colour.b == ui_red_text_colour.b
		&& colour.a == ui_red_text_colour.a)
	{
		fn_set_ui_object_highlighted_font_colour[obj->type](obj, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
		fn_set_ui_object_highlighted_colour[obj->type](obj, ui_highlighted_text_colour_cycle_to.r, ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, ui_highlighted_text_colour_cycle_to.a);
	}
	else
	{
		fn_set_ui_object_highlighted_font_colour[obj->type](obj, ui_red_text_colour.r, ui_red_text_colour.g, ui_red_text_colour.b, ui_red_text_colour.a);
		fn_set_ui_object_highlighted_colour[obj->type](obj, ui_red_text_colour.r, ui_red_text_colour.g, ui_red_text_colour.b, ui_red_text_colour.a);
	}
}

// FUNCTION: 0x4a3b90
void menubar_pulse_function(UI_OBJECT *obj, int arg)
{
	RGB_COLOUR colour = fn_get_ui_object_colour[obj->type](obj);

	if (colour.r == 255 && colour.g == 255 && colour.b == 255 && colour.a == 128)
		fn_set_ui_object_colour[obj->type](obj, 255, 255, 255, 0);
	else
		fn_set_ui_object_colour[obj->type](obj, 255, 255, 255, 128);
}

// FUNCTION: 0x4a3bf0
void screen_left_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *selected = get_ui_selected_object();

	set_ui_object_time_function(obj, NULL);
	fn_set_ui_object_time_colour_function[obj->type](obj, NULL);
	fn_set_ui_object_time_colour_function[selected->type](selected, NULL);
	fn_set_ui_object_highlighted_font_colour_start[selected->type](selected, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
	fn_set_ui_object_highlighted_font_colour_end[selected->type](selected, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, 0);
	fn_set_ui_object_highlighted_colour_start[selected->type](selected, ui_highlighted_text_colour_cycle_to.r, ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, ui_highlighted_text_colour_cycle_to.a);
	fn_set_ui_object_highlighted_colour_end[selected->type](selected, ui_highlighted_text_colour_cycle_to.r,
		ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, 0);
	fn_set_ui_object_colour_t_value_increment_type[selected->type](selected, 0);
	fn_set_ui_object_colour_time_length[selected->type](selected, fn_get_ui_object_position_time_length[selected->type](selected));
	reset_colour_time_values(selected);
	set_screen_animation(0, NULL);
	fn_set_ui_object_time_colour_function[selected->type](selected, screen_animation_finished_function);
	set_screen_animation(1, selected);
}

// FUNCTION: 0x4a3d20
void screen_animation_finished_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, NULL);
	fn_set_ui_object_time_colour_function[obj->type](obj, NULL);
	set_screen_animation(0, NULL);

	if (screen_animation_callback)
	{
		screen_animation_callback();
		screen_animation_callback = NULL;
	}
	else
	{
		set_game_flow_ui_module_state(2);
	}

	set_gameflow_pop_events_required(1);
}

// FUNCTION: 0x4a3d80
void set_screen_animation_callback(void (*function)(void))
{
	screen_animation_callback = function;
}

// FUNCTION: 0x4a3d90
void *get_screen_animation_callback(void)
{
	return screen_animation_callback;
}

// FUNCTION: 0x4a3da0
void move_menubar(UI_OBJECT *screen, UI_OBJECT *obj, int show_arrows, int around_text, int animate)
{
	float y;
	UI_OBJECT *pulse;
	UI_OBJECT *icon;
	UI_OBJECT *pulse_2;
	UI_OBJECT *right_arrow;
	float arrow_x;
	UI_OBJECT *icon_2;
	UI_OBJECT *bar_icon;
	UI_OBJECT *left_arrow;
	int force;
	float x_size;
	float x;
	float y_size;
	float arrow_y;
	UI_OBJECT *menubar;

	force = 0;
	menubar = get_ui_object(screen, L"MENUBAR");
	icon = get_ui_object(screen, L"MENUBAR_ICON");
	icon_2 = get_ui_object(screen, L"MENUBAR_ICON2");
	pulse = get_ui_object(screen, L"MENUBAR_PULSE");
	pulse_2 = get_ui_object(screen, L"MENUBAR_PULSE2");
	left_arrow = get_ui_object(screen, L"LEFTARROW");
	right_arrow = get_ui_object(screen, L"RIGHTARROW");
	if (left_arrow && right_arrow || force)
	{
		if (show_arrows == 1)
		{

			fn_set_ui_object_drawable[left_arrow->type](left_arrow, 1);
			fn_set_ui_object_drawable[right_arrow->type](right_arrow, 1);
			fn_set_ui_object_drawable[icon->type](icon, 0);
			fn_set_ui_object_drawable[icon_2->type](icon_2, 0);
			fn_set_ui_object_drawable[pulse->type](pulse, 0);
			fn_set_ui_object_drawable[pulse_2->type](pulse_2, 0);
			{
				int type = obj->type;
				if ((type == UI_TYPE_TEXT || type == UI_TYPE_BUTTON) && around_text == 1)
					reposition_arrows_around_text_area(obj, left_arrow, right_arrow, animate);
				else
					reposition_arrows_around_object(obj, left_arrow, right_arrow, 5);

			}
			fit_menubar_around_arrows(screen, obj);
		}
		else
		{

			fn_set_ui_object_drawable[left_arrow->type](left_arrow, 0);
			fn_set_ui_object_drawable[right_arrow->type](right_arrow, 0);
			fn_set_ui_object_drawable[icon->type](icon, 1);
			fn_set_ui_object_drawable[icon_2->type](icon_2, 1);
			fn_set_ui_object_drawable[pulse->type](pulse, 1);
			fn_set_ui_object_drawable[pulse_2->type](pulse_2, 1);
			move_menubar_to_object(menubar, obj);
			x = fn_get_ui_object_virtual_x_end[menubar->type](menubar);
			y = fn_get_ui_object_virtual_y_end[menubar->type](menubar);
			x_size = fn_get_ui_object_virtual_x_size[menubar->type](menubar);
			y_size = fn_get_ui_object_virtual_y_size[menubar->type](menubar);

			if (x < 0.0f)
				bar_icon = icon_2;
			else
				bar_icon = icon;

			arrow_x = fn_get_ui_object_virtual_x_end[bar_icon->type](bar_icon) * x_size + x;
			arrow_y = fn_get_ui_object_virtual_y_end[bar_icon->type](bar_icon) * y_size + y;
			fn_set_ui_object_virtual_x_start[left_arrow->type](left_arrow, arrow_x);
			fn_set_ui_object_virtual_y_start[left_arrow->type](left_arrow, arrow_y);
			fn_set_ui_object_virtual_x_end[left_arrow->type](left_arrow, arrow_x);
			fn_set_ui_object_virtual_y_end[left_arrow->type](left_arrow, arrow_y);
			fn_set_ui_object_virtual_x_start[right_arrow->type](right_arrow, arrow_x);
			fn_set_ui_object_virtual_y_start[right_arrow->type](right_arrow, arrow_y);
			fn_set_ui_object_virtual_x_end[right_arrow->type](right_arrow, arrow_x);
			fn_set_ui_object_virtual_y_end[right_arrow->type](right_arrow, arrow_y);
		}
	}
	else
	{

		fn_set_ui_object_drawable[icon->type](icon, 1);
		fn_set_ui_object_drawable[icon_2->type](icon_2, 1);
		fn_set_ui_object_drawable[pulse->type](pulse, 1);
		fn_set_ui_object_drawable[pulse_2->type](pulse_2, 1);
		move_menubar_to_object(menubar, obj);
	}
}

// FUNCTION: 0x4a40c0
void fit_menubar_around_arrows(UI_OBJECT *screen, UI_OBJECT *obj)
{
	float icon_x;
	float end_x;
	UI_OBJECT *left_arrow;
	UI_OBJECT *right_arrow;
	UI_OBJECT *icon;
	UI_OBJECT *menubar;

	menubar = get_ui_object(screen, L"MENUBAR");
	icon = get_ui_object(screen, L"MENUBAR_ICON");
	left_arrow = get_ui_object(screen, L"LEFTARROW");
	right_arrow = get_ui_object(screen, L"RIGHTARROW");
	icon_x = fn_get_ui_object_virtual_x[icon->type](icon);
	end_x = fn_get_ui_object_x_end[right_arrow->type](right_arrow) + fn_get_ui_object_x_size_end[right_arrow->type](right_arrow);
	end_x -= 1.0f;
	fn_set_ui_object_x_start[menubar->type](menubar, fn_get_ui_object_x_end[menubar->type](menubar));
	fn_set_ui_object_y_start[menubar->type](menubar, fn_get_ui_object_y_end[menubar->type](menubar));
	fn_set_ui_object_x_end[menubar->type](menubar, end_x + icon_x);
	fn_set_ui_object_y_end[menubar->type](menubar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(left_arrow);
	reset_position_time_values(right_arrow);
	reset_position_time_values(menubar);
}

// FUNCTION: 0x4a41d0
void set_draw_area_to_ui_object(UI_OBJECT *obj)
{
	float y_size;
	float x2;
	float x_size;
	float y2;
	float y;
	float x;

	x = fn_get_ui_object_virtual_x[obj->type](obj);
	y = fn_get_ui_object_virtual_y[obj->type](obj);
	x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	x2 = x + x_size;
	y2 = y + y_size;

	if (x < 0.0f)
		x = 0.0f;

	if (y < 0.0f)
		y = 0.0f;

	if (x > 1.0f)
		x = 1.0f;

	if (y > 1.0f)
		y = 1.0f;

	set_application_render_target_draw_area(0, 0, x, y, x2, y2);
	set_application_render_target_aspect(0, 0, x_size * 4.0f, y_size * 3.0f);
}

// FUNCTION: 0x4a42b0
void reset_draw_area(void)
{
	set_application_render_target_draw_area(0, 0, 0.0f, 0.0f, 1.0f, 1.0f);
	set_application_render_target_aspect(0, 0, 4.0f, 3.0f);
}

// FUNCTION: 0x4a42e0
void reposition_arrows_around_text_area(UI_OBJECT *obj, UI_OBJECT *left_arrow, UI_OBJECT *right_arrow, int animate)
{
	float arrow_height;
	float gap;
	float arrow_width;
	float x;
	TEXT_AREA area;
	float offset;
	float y;

	get_ui_object_text_area(obj, &area);
	arrow_width = fn_get_ui_object_x_size[left_arrow->type](left_arrow);
	arrow_height = fn_get_ui_object_y_size[left_arrow->type](left_arrow);
	arrow_width = arrow_width / get_screen_width(main_screen);
	arrow_height = arrow_height / get_screen_height(main_screen);
	offset = (area.height - arrow_height) * 1.0f;
	gap = arrow_width * 0.3f;
	x = area.x - arrow_width - gap;
	y = area.y;
	y += offset;

	if (animate)
	{
		fn_set_ui_object_virtual_x_start[left_arrow->type](left_arrow, fn_get_ui_object_virtual_x_end[left_arrow->type](left_arrow));
		fn_set_ui_object_virtual_y_start[left_arrow->type](left_arrow, fn_get_ui_object_virtual_y_end[left_arrow->type](left_arrow));
	}
	else
	{
		fn_set_ui_object_virtual_x_start[left_arrow->type](left_arrow, x);
		fn_set_ui_object_virtual_y_start[left_arrow->type](left_arrow, y);
	}

	fn_set_ui_object_virtual_x_end[left_arrow->type](left_arrow, x);
	fn_set_ui_object_virtual_y_end[left_arrow->type](left_arrow, y);
	x = area.x + area.width + gap;

	if (animate)
	{
		fn_set_ui_object_virtual_x_start[right_arrow->type](right_arrow, fn_get_ui_object_virtual_x_end[right_arrow->type](right_arrow));
		fn_set_ui_object_virtual_y_start[right_arrow->type](right_arrow, fn_get_ui_object_virtual_y_end[right_arrow->type](right_arrow));
	}
	else
	{
		fn_set_ui_object_virtual_x_start[right_arrow->type](right_arrow, x);
		fn_set_ui_object_virtual_y_start[right_arrow->type](right_arrow, y);
	}

	fn_set_ui_object_virtual_x_end[right_arrow->type](right_arrow, x);
	fn_set_ui_object_virtual_y_end[right_arrow->type](right_arrow, y);
	if (animate)
	{
		reset_position_time_values(left_arrow);
		reset_position_time_values(right_arrow);
	}
}

// FUNCTION: 0x4a44c0
void get_ui_object_text_area(UI_OBJECT *obj, TEXT_AREA *area)
{
	int x_direction;
	int y_direction;
	float x_size;
	float x;
	float y_size;
	float y;
	float centre_x;
	float centre_y;
	float x_offset;
	float y_offset;

	x_direction = 1;
	y_direction = 1;
	get_ui_object_text_size(obj, &area->width, &area->height);
	x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	x = fn_get_ui_object_virtual_x_end[obj->type](obj);
	y = fn_get_ui_object_virtual_y_end[obj->type](obj);
	centre_x = x + x_size / 2.0f;
	centre_y = y + y_size / 2.0f;
	x_offset = fn_get_ui_object_x_justify_offset[obj->type](obj);
	y_offset = fn_get_ui_object_y_justify_offset[obj->type](obj);

	switch (fn_get_ui_object_text_justify[obj->type](obj))
	{
		case 0:
			area->x = centre_x - area->width * 0.5f;
			area->y = centre_y - area->height * 0.5f;
			x_direction = 1;
			y_direction = 1;
			break;

		case 1:
			area->x = x;
			area->y = centre_y - area->height * 0.5f;
			x_direction = 1;
			y_direction = 1;
			break;

		case 2:
			area->x = x + x_size - area->width;
			area->y = centre_y - area->height * 0.5f;
			x_direction = -1;
			y_direction = 1;
			break;

		case 3:
			area->x = centre_x - area->width * 0.5f;
			area->y = y;
			x_direction = 1;
			y_direction = 1;
			break;

		case 4:
			area->x = x;
			area->y = y;
			x_direction = 1;
			y_direction = 1;
			break;

		case 5:
			area->x = x + x_size - area->width;
			area->y = y;
			x_direction = -1;
			y_direction = 1;
			break;

		case 6:
			area->x = centre_x - area->width * 0.5f;
			area->y = y + y_size - area->height;
			x_direction = 1;
			y_direction = -1;
			break;

		case 7:
			area->x = x;
			area->y = y + y_size - area->height;
			x_direction = 1;
			y_direction = -1;
			break;

		case 8:
			area->x = x + x_size - area->width;
			area->y = y + y_size - area->height;
			x_direction = -1;
			y_direction = -1;
			break;

		default:
#line 1768 "\fr3\source\ui\ui_funcs.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("NOT A RECOGNISED UI TEXT JUSTIFY ENUMERTION");
			break;
	}

	area->y += y_offset * y_direction;
	area->x += x_offset * x_direction;
}

// FUNCTION: 0x4a46e0
void get_ui_object_text_size(UI_OBJECT *obj, float *width, float *height)
{
	wchar_t *text = fn_get_ui_object_text[obj->type](obj);

	if (!text)
	{
		int text_enum = fn_get_ui_object_text_enum[obj->type](obj);

		if (text_enum)
			text = get_text(text_enum);
	}

	if (get_ui_selected_object() == obj)
		set_font_type(fn_get_ui_object_highlighted_font_type[obj->type](obj));
	else
		set_font_type(fn_get_ui_object_font_type[obj->type](obj));

	*width = get_font_string_length(text);
	*height = get_font_height();
	*width = *width / get_screen_width(main_screen);
	*height = *height / get_screen_height(main_screen);
}

// FUNCTION: 0x4a4780
int get_difficulty_level_text(int difficulty_level)
{
	int text = -1;

	switch (difficulty_level)
	{
		case 1:
			text = 269;
			break;

		case 3:
			text = 270;
			break;

		case 2:
			text = 271;
			break;

		default:
#line 1862
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid difficulty_level_type in competition data");
			break;
	}

	return text;
}

// FUNCTION: 0x4a47e0
void initialise_connection_indicator(UI_OBJECT *obj)
{
	char id[256];
	int graphic;

	wchar_to_char(id, fn_get_ui_object_id[obj->type](obj));

	if (strcmp(id, "CONNECTION_INDICATOR"))
		obj = get_ui_object(obj, L"CONNECTION_INDICATOR");

	fn_set_ui_object_clear[obj->type](obj, 1);
	fn_set_ui_object_autosize[obj->type](obj, 1);
	graphic = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\NET\\CONPAN.PSD");
	fn_set_ui_object_texture_graphic_enum[obj->type](obj, graphic);
	fn_set_ui_object_colour[obj->type](obj, 0x66, 0x66, 0x66, 0xff);
	fn_set_ui_object_draw_function[obj->type](obj, connection_indicator_draw_function);
	set_connection_indicator_ping(obj, 0);
}

// FUNCTION: 0x4a48a0
void connection_indicator_draw_function(UI_OBJECT *obj, int arg)
{
	float x_size;
	int alpha;
	float y;
	void *graphic;
	int height;
	int ping;
	float y_size;
	RGB_COLOUR *colour;
	int width;
	RGB_COLOUR off_colour;
	float x;
	RGB_COLOUR good_colour;
	RGB_COLOUR bad_colour;

	off_colour.r = 0x33;
	off_colour.g = 0x33;
	off_colour.b = 0x33;
	off_colour.a = 0xff;
	good_colour.r = 0x62;
	good_colour.g = 0xcc;
	good_colour.b = 0xe6;
	good_colour.a = 0xff;
	bad_colour.r = 0xde;
	bad_colour.g = 0xcc;
	bad_colour.b = 0;
	bad_colour.a = 0xff;
	width = get_screen_width(main_screen);
	height = get_screen_height(main_screen);
	graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\NET\\CONTIK.PSD");
	x = fn_get_ui_object_x[obj->type](obj);
	y = fn_get_ui_object_y[obj->type](obj);
	x_size = fn_get_ui_object_x_size[obj->type](obj);
	y_size = fn_get_ui_object_y_size[obj->type](obj);
	x = x * (1.0f / width);
	y = y * (1.0f / height);
	x_size = x_size * (1.0f / width);
	y_size = y_size * (1.0f / height);
	draw_texture_graphic_alpha_test_virtual(x, y, x + x_size, y + y_size, 5, 0x7f, graphic, off_colour);
	ping = fn_get_ui_object_item_number[obj->type](obj);

	if (ping <= 100)
	{
		alpha = 0x7f;
		colour = &good_colour;
	}
	else if (ping <= 120)
	{
		alpha = 0x99;
		colour = &good_colour;
	}
	else if (ping <= 140)
	{
		alpha = 0xb1;
		colour = &good_colour;
	}
	else if (ping <= 160)
	{
		alpha = 0xcc;
		colour = &good_colour;
	}
	else if (ping <= 180)
	{
		alpha = 0xe5;
		colour = &bad_colour;
	}
	else
	{
		alpha = 0xff;
		colour = &bad_colour;
	}
	draw_texture_graphic_alpha_test_virtual(x, y, x + x_size, y + y_size, 5, alpha, graphic, *colour);
}

// FUNCTION: 0x4a4a50
void set_connection_indicator_ping(UI_OBJECT *obj, int ping)
{
	fn_set_ui_object_item_number[obj->type](obj, ping);
}

// FUNCTION: 0x4a4a60
LINKED_LIST_ELEMENT *get_linked_list_element_by_index(LINKED_LIST *linked_list, int index)
{
	int number_of_elements = get_linked_list_number_of_elements(linked_list);
	LINKED_LIST_ELEMENT *element = linked_list->first_element;
	int i;

	for (i = 0; i < index; i++)
		element = element->next;

	return element;
}

// FUNCTION: 0x4a4a90
void add_wrapped_text_to_pop_up_list(wchar_t *text, UI_OBJECT *list, int font_type, RGB_COLOUR font_colour, RGB_COLOUR colour)
{
	UI_OBJECT *obj = add_to_pop_up_list(text, list, NULL, 0, font_type, font_colour);
	TEXT_AREA area;
	float height;
	float pixel_size;
	float y_size;

	fn_set_ui_object_colour[obj->type](obj, colour.r, colour.g, colour.b, colour.a);
	fn_set_ui_object_clear[obj->type](obj, 0);
	get_ui_object_text_area(obj, &area);
	height = get_screen_height(main_screen) * area.height;
	pixel_size = 1.0f / fn_get_ui_object_y_size[list->type](list);
	y_size = height * pixel_size + 2.0f * pixel_size;
	fn_set_ui_object_virtual_y_size[obj->type](obj, y_size);
}

// FUNCTION: 0x4a4b40
void stack_ui_objects(UI_OBJECT **objects, float *lines)
{
	float y;
	float *line;
	UI_OBJECT **object = objects;

	line = NULL;
	y = fn_get_ui_object_virtual_y[(*objects)->type](*objects);
	if (lines)
		line = lines;

	while (*object)
	{
		float object_y;

		fn_set_ui_object_virtual_y[(*object)->type](*object, y);
		object_y = fn_get_ui_object_virtual_y[(*object)->type](*object);
		y = fn_get_ui_object_virtual_y_size[(*object)->type](*object) + object_y;

		if (lines)
		{
			*line = get_screen_height(main_screen) * y;
			line++;
		}

		object++;
	}
}

// FUNCTION: 0x4a4be0
void set_button_font_colours(UI_OBJECT *obj)
{
	if (fn_get_ui_object_disabled[obj->type](obj))
		fn_set_ui_object_font_colour[obj->type](obj, ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
	else
	{
		fn_set_ui_object_font_colour[obj->type](obj, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
		fn_set_ui_object_highlighted_font_colour[obj->type](obj, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
	}
}

// FUNCTION: 0x4a4c80
void set_button_colours(UI_OBJECT *obj)
{
	internal_set_button_colours(obj);
}

// FUNCTION: 0x4a4c90
void set_button_disabled(UI_OBJECT *obj, int disabled)
{
	fn_set_ui_object_disabled[obj->type](obj, disabled);

	if (disabled)
		fn_set_ui_object_font_colour[obj->type](obj, ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
	else
		fn_set_ui_object_font_colour[obj->type](obj, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);

	reset_time_values(obj);
}

// FUNCTION: 0x4a4d20
void go_to_main_menu(void)
{
	reset_gameflow_previous_ui_modules();
	set_next_ui_module(19);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4a4d40
void initialise_menubar_icon(UI_OBJECT *screen)
{
	UI_OBJECT *icon = get_ui_object(screen, L"MENUBAR_ICON");
	UI_OBJECT *pulse;
	void *graphic;

	graphic = get_enter_graphic();
	fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
	pulse = get_ui_object(screen, L"MENUBAR_PULSE");
	fn_set_ui_object_colour_t_value_increment_type[pulse->type](pulse, 2);
	fn_set_ui_object_colour_time_length[pulse->type](pulse, PULSE_TIME_LENGTH);
	fn_set_ui_object_time_colour_function[pulse->type](pulse, menubar_pulse_function);
}

// FUNCTION: 0x4a4db0
void stop_selected_button_flash(UI_OBJECT *selected)
{
	if (selected && selected->type == UI_TYPE_BUTTON)
	{
		if (fn_get_ui_object_time_colour_function[selected->type](selected) == selected_button_flash_function)
		{
			fn_set_ui_object_time_size_function[selected->type](selected, NULL);
			fn_set_ui_object_time_colour_function[selected->type](selected, NULL);
			fn_set_ui_object_time_position_function[selected->type](selected, NULL);
			fn_set_ui_object_highlighted_font_colour_start[selected->type](selected, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
			fn_set_ui_object_highlighted_font_colour_end[selected->type](selected, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, 0);
			fn_set_ui_object_highlighted_colour_start[selected->type](selected, ui_highlighted_text_colour_cycle_to.r, ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, ui_highlighted_text_colour_cycle_to.a);
			fn_set_ui_object_highlighted_colour_end[selected->type](selected, ui_highlighted_text_colour_cycle_to.r,
				ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, 0);
			fn_set_ui_object_colour_t_value_increment_type[selected->type](selected, 0);
			fn_set_ui_object_colour_time_length[selected->type](selected, fn_get_ui_object_position_time_length[selected->type](selected));
		}
	}
}
