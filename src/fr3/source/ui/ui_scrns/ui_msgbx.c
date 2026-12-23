/* \fr3\source\ui\ui_scrns\ui_msgbx.c: the message boxes that pop up over a screen, with one button (OK), two (yes and no) or none.
   Function names from FR2, the FR3-only ones are ours. Original range 0x4b77a0-0x4b8b01. */

#include <stddef.h>
#include <debug.h>
#include <rgb.h>
#include <translat.h>
#include <ev_push.h>
#include <ui_attrs.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_msgbx.h>

#define BOX_TIME 0.166667
#define LOADING_ICON_TIME 0.166667f
#define PULSE_TIME 0.266667f

enum POPUP_BUTTONS
{
	POPUP_BUTTON_INVALID,
	POPUP_BUTTON_OK,
	POPUP_BUTTON_YES,
	POPUP_BUTTON_NO,
	NUM_POPUP_BUTTONS
};

/* which end of a button its icon is at */
enum POPUP_ICON_POSITIONS
{
	POPUP_ICON_POSITION_INVALID,
	POPUP_ICON_POSITION_LEFT,
	POPUP_ICON_POSITION_RIGHT
};

extern void *get_enter_graphic(void);
extern void func_4a3b90(UI_OBJECT *obj, int arg);
extern int get_ui_error_screen_drawable(void);
extern void error_screen_events(void);
extern void add_error_screen_to_current_module(UI_OBJECT *parent);
extern void net_search_load_graphics(void);
extern void net_search_free_graphics(void);
extern void net_search_draw_loading_bar(UI_OBJECT *obj, int arg);

void create_popup_button(UI_OBJECT *parent, int index, int item_number, float y, wchar_t *text, int icon_position, float width);
void activate_a_popup_box_for_player(int player, wchar_t *text, int is_query_box, UI_OBJECT_NOTIFY_FUNCTION function, int is_modal,
	int fade_up);
void add_popup_box_to_screen(UI_OBJECT *parent);
void a_default_popup_notify_function(UI_OBJECT *obj, int arg);
void a_blank_popup_notify_function(UI_OBJECT *obj, int arg);
void set_a_popup_box_colour(RGB_COLOUR colour);
void popup_box_time_function(UI_OBJECT *obj, int arg);
void loading_icon_draw_function(UI_OBJECT *obj, int arg);
void popup_box_draw_function(UI_OBJECT *obj, int arg);

UI_OBJECT *previous_ui_object_highlight = 0;
UI_OBJECT *popup_icon = 0;
UI_OBJECT *popup_bottom_bar = 0;
UI_OBJECT *popup_background = 0;
UI_OBJECT *popup_text = 0;
UI_OBJECT *popup_fade_layer = 0;
UI_OBJECT *popup_title = 0;
UI_OBJECT *popup_box = 0;
int popup_modal_flag = 0;
int popup_player = 0;
int popup_question_texture = 0;
int popup_warning_texture = 0;
int loading_box_active = 0;
UI_OBJECT *a_popup_button[NUM_POPUP_BUTTONS];
UI_OBJECT *popup_button_bar[NUM_POPUP_BUTTONS];
UI_OBJECT *popup_button_icon[NUM_POPUP_BUTTONS];
UI_OBJECT *popup_button_text[NUM_POPUP_BUTTONS];
UI_OBJECT *popup_button_ring[NUM_POPUP_BUTTONS];
RGB_COLOUR popup_box_colour_normal;
RGB_COLOUR popup_box_colour_warning;

// FUNCTION: 0x4b77a0
UI_OBJECT *initialise_ui_message_box(UI_OBJECT *parent)
{
	unsigned char g;
	unsigned char a;
	unsigned char b;
	unsigned char r;
	int i;

	if (popup_box)
	{
#line 113 "\fr3\source\ui\ui_scrns\ui_msgbx.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Only allowed to create one popup box");
	}
	popup_box_colour_normal.r = 0;
	popup_box_colour_normal.g = 0;
	popup_box_colour_normal.b = 0;
	popup_box_colour_normal.a = 0xff;
	popup_box_colour_warning.r = 0x2c;
	popup_box_colour_warning.g = 0x40;
	popup_box_colour_warning.b = 0x75;
	popup_box_colour_warning.a = 0xfa;
	r = 0xff;
	g = 0xf9;
	b = 0x87;
	a = 0xff;
	popup_question_texture = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\QUESTION.PSD");
	popup_warning_texture = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\EXCLA.PSD");
	for (i = 0; i < NUM_POPUP_BUTTONS; i++)
	{
		a_popup_button[i] = 0;
		popup_button_text[i] = 0;
		popup_button_bar[i] = 0;
		popup_button_ring[i] = 0;
		popup_button_icon[i] = 0;
	}
	popup_fade_layer = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_object_id, L"MSGBOX_BG",
		ui_attr_parent, parent,
		ui_attr_position_start, 0.0, 0.0,
		ui_attr_position_end, 0.0, 0.0,
		ui_attr_size_start, 1.0, 1.0,
		ui_attr_size_end, 1.0, 1.0,
		ui_attr_colour_start, 0xff, 0xff, 0xff, 0xff,
		ui_attr_colour_end, 0xff, 0xff, 0xff, 0xff,
		ui_attr_time_length, BOX_TIME,
		ui_attr_draw_function, popup_box_draw_function,
		ui_attr_end);
	fn_set_ui_object_texture_graphic_enum[popup_fade_layer->type](popup_fade_layer,
		get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\GRADY.PSD"));
	popup_box = create_ui_object(UI_TYPE_AREA,
		ui_attr_parent, popup_fade_layer,
		ui_attr_object_id, L"MSGBOX_OBJ_1",
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_text, L"",
		ui_attr_clear, 1,
		ui_attr_colour_start, 0xff, 0xff, 0xff, 0xff,
		ui_attr_colour_end, 0xff, 0xff, 0xff, 0xff,
		ui_attr_text_word_wrap, 1,
		ui_attr_justify_offset, 0.05, 0.0,
		ui_attr_font_colour_start, 0xff, 0xff, 0xff, 0xff,
		ui_attr_font_colour_end, 0xff, 0xff, 0xff, 0xff,
		ui_attr_time_length, BOX_TIME,
		ui_attr_end);
	popup_background = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_parent, popup_box,
		ui_attr_object_id, L"MSGBOX_OBJ_2",
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 0.85,
		ui_attr_colour_start, popup_box_colour_normal.r, popup_box_colour_normal.g, popup_box_colour_normal.b, popup_box_colour_normal.a,
		ui_attr_colour_end, popup_box_colour_normal.r, popup_box_colour_normal.g, popup_box_colour_normal.b, popup_box_colour_normal.a,
		ui_attr_clear, 1,
		ui_attr_time_length, BOX_TIME,
		ui_attr_end);
	popup_icon = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_parent, popup_box,
		ui_attr_object_id, L"MSGBOX_OBJ_3",
		ui_attr_virtual_position, 0.432813, 0.21,
		ui_attr_virtual_size, 0.13125, 0.175,
		ui_attr_colour_start, r, g, b, a,
		ui_attr_colour_end, r, g, b, a,
		ui_attr_texture_graphic_enum, popup_question_texture,
		ui_attr_end);
	popup_title = create_ui_object(UI_TYPE_AREA,
		ui_attr_parent, popup_box,
		ui_attr_object_id, L"MSGBOX_OBJ_4",
		ui_attr_virtual_position, 0.0, 0.08,
		ui_attr_virtual_size, 1.0, 0.14,
		ui_attr_colour_start, 0, 0, 0, 0x5c,
		ui_attr_colour_end, 0, 0, 0, 0x5c,
		ui_attr_clear, 1,
		ui_attr_drawable, 0,
		ui_attr_text, L"",
		ui_attr_text_justify, 0,
		ui_attr_font_colour_start, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a,
		ui_attr_font_colour_end, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a,
		ui_attr_font_type, 1,
		ui_attr_time_length, BOX_TIME,
		ui_attr_end);
	popup_text = create_ui_object(UI_TYPE_TEXT,
		ui_attr_parent, popup_box,
		ui_attr_object_id, L"MSGBOX_OBJ_5",
		ui_attr_virtual_position, 0.05, 0.3,
		ui_attr_virtual_size, 0.9, 0.46,
		ui_attr_clear, 1,
		ui_attr_text, L"",
		ui_attr_text_justify, 0,
		ui_attr_font_colour_start, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a,
		ui_attr_font_colour_end, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a,
		ui_attr_font_type, 2,
		ui_attr_time_length, BOX_TIME,
		ui_attr_text_word_wrap, 1,
		ui_attr_end);
	popup_bottom_bar = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_parent, popup_box,
		ui_attr_object_id, L"MSGBOX_OBJ_6",
		ui_attr_virtual_position, 0.0, 0.86,
		ui_attr_virtual_size, 1.0, 0.14,
		ui_attr_colour_start, popup_box_colour_normal.r, popup_box_colour_normal.g, popup_box_colour_normal.b, popup_box_colour_normal.a,
		ui_attr_colour_end, popup_box_colour_normal.r, popup_box_colour_normal.g, popup_box_colour_normal.b, popup_box_colour_normal.a,
		ui_attr_clear, 1,
		ui_attr_time_length, BOX_TIME,
		ui_attr_end);
	create_popup_button(popup_box, POPUP_BUTTON_YES, 100, 0.78f, L"", POPUP_ICON_POSITION_LEFT, 0.333f);
	create_popup_button(popup_box, POPUP_BUTTON_NO, 101, 0.78f, L"", POPUP_ICON_POSITION_RIGHT, 0.333f);
	create_popup_button(popup_box, POPUP_BUTTON_OK, 103, 0.78f, L"", POPUP_ICON_POSITION_LEFT, 0.2f);
	set_ui_object_horizontal_connection(a_popup_button[POPUP_BUTTON_YES], a_popup_button[POPUP_BUTTON_NO]);
	set_ui_object_horizontal_connection(a_popup_button[POPUP_BUTTON_NO], a_popup_button[POPUP_BUTTON_YES]);
	fn_set_ui_object_drawable[popup_fade_layer->type](popup_fade_layer, 0);
	return popup_box;
}

// FUNCTION: 0x4b7d80
void create_popup_button(UI_OBJECT *parent, int index, int item_number, float y, wchar_t *text, int icon_position, float width)
{
	float icon_width;
	float icon_x;
	float x;
	float text_x;

	x = 0.5f - width * 0.5f;
	icon_width = 0.165f / (width * 4.0f);
	switch (icon_position)
	{
		case POPUP_ICON_POSITION_LEFT:
			icon_x = 0.0f;
			text_x = 0.0f;
			break;
		case POPUP_ICON_POSITION_RIGHT:
			text_x = 0.0f;
			icon_x = 1.0f - icon_width;
			break;
		default:
			icon_x = 0.0f;
			text_x = 0.0f;
#line 358 "\fr3\source\ui\ui_scrns\ui_msgbx.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Button Icon Position (%d)", icon_position);
			break;
	}
	a_popup_button[index] = create_ui_object(UI_TYPE_BUTTON,
		ui_attr_object_id, L"MSGBX_BUTTON_OBJECT",
		ui_attr_parent, parent,
		ui_attr_item_number, item_number,
		ui_attr_size, width, 0.055,
		ui_attr_colour, 0xff, 0xff, 0, 0,
		ui_attr_highlighted_colour, 0xff, 0xff, 0, 0x4c,
		ui_attr_position, x, y,
		ui_attr_texture_graphic_enum, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\BUTTON.PSD"),
		ui_attr_end);
	popup_button_text[index] = create_ui_object(UI_TYPE_TEXT,
		ui_attr_object_id, L"MSGBX_BUTTON_TEXT",
		ui_attr_parent, a_popup_button[index],
		ui_attr_size, 1.0, 1.0,
		ui_attr_position, text_x, 0.0,
		ui_attr_colour, 0xff, 0xff, 0xff, 0xff,
		ui_attr_font_colour_start, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a,
		ui_attr_font_colour_end, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a,
		ui_attr_highlighted_font_colour, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a,
		ui_attr_font_type, 2,
		ui_attr_highlighted_font_type, 2,
		ui_attr_time_length, 0.4,
		ui_attr_text, text,
		ui_attr_end);
	popup_button_bar[index] = create_ui_object(UI_TYPE_AREA,
		ui_attr_parent, a_popup_button[index],
		ui_attr_virtual_position, icon_x, 0.0,
		ui_attr_virtual_size, icon_width, 1.0,
		ui_attr_colour_start, 0, 0, 0, 0xff,
		ui_attr_colour_end, 0, 0, 0, 0xff,
		ui_attr_clear, 1,
		ui_attr_drawable, 1,
		ui_attr_end);
	popup_button_ring[index] = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_object_id, L"BAR_PULSE",
		ui_attr_parent, popup_button_bar[index],
		ui_attr_size, 1.0, 1.0,
		ui_attr_position, 0.0, 0.0,
		ui_attr_colour, 0xff, 0xff, 0xff, 0x80,
		ui_attr_colour_end, 0xff, 0xff, 0xff, 0,
		ui_attr_texture_graphic_enum, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\MENU_RNG.PSD"),
		ui_attr_end);
	fn_set_ui_object_colour_t_value_increment_type[popup_button_ring[index]->type](popup_button_ring[index], 2);
	fn_set_ui_object_colour_time_length[popup_button_ring[index]->type](popup_button_ring[index], PULSE_TIME);
	fn_set_ui_object_time_colour_function[popup_button_ring[index]->type](popup_button_ring[index], func_4a3b90);
	popup_button_icon[index] = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_object_id, L"BAR_ICON",
		ui_attr_parent, popup_button_bar[index],
		ui_attr_size, 1.0, 1.0,
		ui_attr_position, 0.0, 0.0,
		ui_attr_colour, 0xff, 0xff, 0xff, 0xff,
		ui_attr_end);
	{
		void *graphic = get_enter_graphic();

		fn_set_ui_object_texture_graphic[popup_button_icon[index]->type](popup_button_icon[index], graphic);
	}
}

// FUNCTION: 0x4b80c0
void activate_a_popup_box(wchar_t *text, int is_query_box, UI_OBJECT_NOTIFY_FUNCTION function, int is_modal)
{
	activate_a_popup_box_for_player(0, text, is_query_box, function, is_modal, 1);
}

// FUNCTION: 0x4b80e0
void activate_a_popup_box_for_player(int player, wchar_t *text, int is_query_box, UI_OBJECT_NOTIFY_FUNCTION function, int is_modal,
	int fade_up)
{
	UI_OBJECT *screen;

	popup_player = player;
	popup_modal_flag = is_modal;
	screen = get_ui_screen_stack_head();
	add_popup_box_to_screen(screen);
	set_ui_object_time_function(popup_fade_layer, popup_box_time_function);
	reset_time_values(popup_fade_layer);
	fn_set_ui_object_drawable[popup_fade_layer->type](popup_fade_layer, 1);
	fn_set_ui_object_drawable[popup_box->type](popup_box, 0);
	if (is_query_box)
	{
		set_a_popup_box_title(get_text(0x1ab));
		fn_set_ui_object_texture_graphic_enum[popup_icon->type](popup_icon, popup_question_texture);
	}
	else
	{
		set_a_popup_box_title(get_text(0x1ac));
		fn_set_ui_object_texture_graphic_enum[popup_icon->type](popup_icon, popup_warning_texture);
	}
	set_a_popup_box_colour(popup_box_colour_normal);
	fn_set_ui_object_text[popup_text->type](popup_text, text);
	if (popup_modal_flag)
	{
		float x_size = fn_get_ui_object_virtual_x_size[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES]);

		fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 1);
		if (function)
		{
			fn_set_ui_object_function[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], function);
			fn_set_ui_object_function[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], function);
			fn_set_ui_object_function[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], function);
		}
		else
		{
			fn_set_ui_object_function[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES],
				a_default_popup_notify_function);
			fn_set_ui_object_function[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO],
				a_default_popup_notify_function);
			fn_set_ui_object_function[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK],
				a_default_popup_notify_function);
		}
		if (is_query_box)
		{
			fn_set_ui_object_text[popup_button_text[POPUP_BUTTON_YES]->type](popup_button_text[POPUP_BUTTON_YES], get_text(0x2cf));
			fn_set_ui_object_text[popup_button_text[POPUP_BUTTON_NO]->type](popup_button_text[POPUP_BUTTON_NO], get_text(0x2b6));
			fn_set_ui_object_virtual_x[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 0.5f - x_size);
			fn_set_ui_object_virtual_x[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], 0.5f);
			fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 1);
			fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], 1);
			fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], 0);
		}
		else
		{
			fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 0);
			fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], 0);
			fn_set_ui_object_text[popup_button_text[POPUP_BUTTON_OK]->type](popup_button_text[POPUP_BUTTON_OK], get_text(0x2b9));
			fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], 1);
		}
		previous_ui_object_highlight = get_ui_selected_object();
		reset_ui_object(previous_ui_object_highlight);
		if (fn_get_ui_object_drawable[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO]))
			set_ui_selected_object(a_popup_button[POPUP_BUTTON_NO]);
		else
			set_ui_selected_object(a_popup_button[POPUP_BUTTON_OK]);
	}
	else
	{
		fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 0);
		fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], 0);
		previous_ui_object_highlight = 0;
	}
	if (fade_up)
	{
		reset_time_values(popup_fade_layer);
		reset_time_values(popup_box);
		reset_time_values(popup_title);
		reset_time_values(popup_text);
	}
	else
	{
		set_ui_object_start_time(popup_background, fn_get_ui_object_colour_time_length[popup_background->type](popup_background));
		set_ui_object_start_time(popup_text, fn_get_ui_object_colour_time_length[popup_text->type](popup_text));
		set_ui_object_start_time(popup_fade_layer, fn_get_ui_object_colour_time_length[popup_fade_layer->type](popup_fade_layer));
		set_ui_object_start_time(popup_title, fn_get_ui_object_colour_time_length[popup_title->type](popup_title));
		set_ui_object_start_time(a_popup_button[POPUP_BUTTON_YES],
			fn_get_ui_object_colour_time_length[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES]));
		set_ui_object_start_time(a_popup_button[POPUP_BUTTON_NO],
			fn_get_ui_object_colour_time_length[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO]));
		set_ui_object_start_time(popup_box, fn_get_ui_object_colour_time_length[popup_box->type](popup_box));
	}
	fn_set_ui_object_animating_colour_flag[popup_text->type](popup_text, fade_up);
	fn_set_ui_object_animating_colour_flag[popup_fade_layer->type](popup_fade_layer, fade_up);
	fn_set_ui_object_animating_colour_flag[popup_title->type](popup_title, fade_up);
	fn_set_ui_object_animating_colour_flag[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], fade_up);
	fn_set_ui_object_animating_colour_flag[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], fade_up);
	fn_set_ui_object_animating_colour_flag[popup_box->type](popup_box, fade_up);
	if (get_ui_error_screen_drawable())
	{
		add_error_screen_to_current_module(screen);
		move_event_to_head(error_screen_events);
	}
}

// FUNCTION: 0x4b8560
void deactivate_a_popup_box(void)
{
	if (loading_box_active == 1)
	{
		deactivate_a_loading_box();
		return;
	}
	if (get_ui_error_screen_drawable())
		pop_events(error_screen_events);
	fn_set_ui_object_drawable[popup_fade_layer->type](popup_fade_layer, 0);
	if (previous_ui_object_highlight)
		set_ui_selected_object(previous_ui_object_highlight);
	previous_ui_object_highlight = 0;
	fn_set_ui_object_state[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], 0);
	fn_set_ui_object_state[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 0);
	fn_set_ui_object_state[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], 0);
	if (fn_get_ui_object_parent[popup_fade_layer->type](popup_fade_layer))
		delete_ui_object_from_parents_list(popup_fade_layer);
	if (get_ui_error_screen_drawable())
		push_events(error_screen_events, "ui_error events");
}

// FUNCTION: 0x4b8630
void add_popup_box_to_screen(UI_OBJECT *parent)
{
	if (fn_get_ui_object_parent[popup_fade_layer->type](popup_fade_layer))
		delete_ui_object_from_parents_list(popup_fade_layer);
	insert_ui_object_into_parents_list(popup_fade_layer, parent, search_ui_object_for_last_child(parent));
}

// FUNCTION: 0x4b8670
void a_default_popup_notify_function(UI_OBJECT *obj, int arg)
{
	deactivate_a_popup_box();
}

// FUNCTION: 0x4b8680
void a_blank_popup_notify_function(UI_OBJECT *obj, int arg)
{
	ui_select_sound_effect = 0;
}

// FUNCTION: 0x4b8690
void a_message_box(wchar_t *text)
{
	activate_a_popup_box(text, 0, NULL, 1);
}

// FUNCTION: 0x4b86b0
void a_warning_box(wchar_t *text)
{
	activate_a_popup_box(text, 0, NULL, 1);
	set_a_popup_box_colour(popup_box_colour_warning);
}

// FUNCTION: 0x4b86d0
void a_message_box_without_ok_button(wchar_t *text)
{
	activate_a_popup_box(text, 0, a_blank_popup_notify_function, 1);
	fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], 0);
}

// FUNCTION: 0x4b8700
void a_message_box_with_function(wchar_t *text, UI_OBJECT_NOTIFY_FUNCTION function)
{
	activate_a_popup_box(text, 0, function, 1);
}

// FUNCTION: 0x4b8720
void set_a_popup_box_button_text(wchar_t *button1_text, wchar_t *button2_text)
{
	fn_set_ui_object_text[popup_button_text[POPUP_BUTTON_YES]->type](popup_button_text[POPUP_BUTTON_YES], button1_text);
	fn_set_ui_object_text[popup_button_text[POPUP_BUTTON_NO]->type](popup_button_text[POPUP_BUTTON_NO], button2_text);
}

// FUNCTION: 0x4b8750
void set_a_popup_box_title(wchar_t *text)
{
	fn_set_ui_object_text[popup_title->type](popup_title, text);
}

// FUNCTION: 0x4b8770
void set_a_popup_box_colour(RGB_COLOUR colour)
{
	fn_set_ui_object_colour_start[popup_background->type](popup_background, colour.r, colour.g, colour.b, colour.a);
	fn_set_ui_object_colour_end[popup_background->type](popup_background, colour.r, colour.g, colour.b, colour.a);
	fn_set_ui_object_colour_start[popup_bottom_bar->type](popup_bottom_bar, colour.r, colour.g, colour.b, colour.a);
	fn_set_ui_object_colour_end[popup_bottom_bar->type](popup_bottom_bar, colour.r, colour.g, colour.b, colour.a);
}

// FUNCTION: 0x4b8810
int is_a_popup_active(void)
{
	return fn_get_ui_object_drawable[popup_fade_layer->type](popup_fade_layer);
}

// FUNCTION: 0x4b8830
void hide_a_popup_box_buttons(void)
{
	fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 0);
	fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], 0);
}

// FUNCTION: 0x4b8860
void popup_box_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, NULL);
	fn_set_ui_object_drawable[popup_box->type](popup_box, 1);
}

// FUNCTION: 0x4b8880
void activate_a_cancel_popup_box(wchar_t *text, UI_OBJECT_NOTIFY_FUNCTION function, int is_modal)
{
	float x;

	activate_a_popup_box_for_player(0, text, 1, function, is_modal, 1);
	fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_YES]->type](a_popup_button[POPUP_BUTTON_YES], 0);
	fn_set_ui_object_text[popup_button_text[POPUP_BUTTON_NO]->type](popup_button_text[POPUP_BUTTON_NO], get_text(0x23f));
	x = 0.5f - fn_get_ui_object_virtual_x_size[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO]) * 0.5f;
	fn_set_ui_object_virtual_x[a_popup_button[POPUP_BUTTON_NO]->type](a_popup_button[POPUP_BUTTON_NO], x);
}

// FUNCTION: 0x4b8900
void activate_a_loading_box(wchar_t *text)
{
	loading_box_active = 1;
	a_message_box_without_ok_button(text);
	fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], 0);
	net_search_load_graphics();
	fn_set_ui_object_draw_function[popup_icon->type](popup_icon, loading_icon_draw_function);
	fn_set_ui_object_colour_start[popup_icon->type](popup_icon, 0xff, 0, 0, 0xff);
	fn_set_ui_object_colour_t_value_increment_type[popup_icon->type](popup_icon, 2);
	set_ui_object_time_length(popup_icon, LOADING_ICON_TIME);
	reset_time_values(popup_icon);
}

// FUNCTION: 0x4b8990
void deactivate_a_loading_box(void)
{
	loading_box_active = 0;
	fn_set_ui_object_draw_function[popup_icon->type](popup_icon, NULL);
	fn_set_ui_object_colour_start[popup_icon->type](popup_icon, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_t_value_increment_type[popup_icon->type](popup_icon, 0);
	reset_time_values(popup_icon);
	net_search_free_graphics();
	deactivate_a_popup_box();
}

// FUNCTION: 0x4b89f0
void activate_a_popup_box_without_ok_button(wchar_t *text, int is_query_box, UI_OBJECT_NOTIFY_FUNCTION function, int is_modal)
{
	activate_a_popup_box(text, is_query_box, function, is_modal);
	fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], 0);
}

// FUNCTION: 0x4b8a10
void deactivate_a_popup_box_without_ok_button(void)
{
	deactivate_a_popup_box();
	fn_set_ui_object_text[popup_button_text[POPUP_BUTTON_OK]->type](popup_button_text[POPUP_BUTTON_OK], get_text(0x2b9));
	fn_set_ui_object_drawable[a_popup_button[POPUP_BUTTON_OK]->type](a_popup_button[POPUP_BUTTON_OK], 1);
}

// FUNCTION: 0x4b8a60
void loading_icon_draw_function(UI_OBJECT *obj, int arg)
{
	net_search_draw_loading_bar(obj, arg);
}

// FUNCTION: 0x4b8a70
void popup_box_draw_function(UI_OBJECT *obj, int arg)
{
	int i;

	for (i = 0; i < NUM_POPUP_BUTTONS; i++)
	{
		if (a_popup_button[i])
		{
			if (fn_get_ui_object_highlighted[a_popup_button[i]->type](a_popup_button[i]))
			{
				fn_set_ui_object_highlighted[popup_button_text[i]->type](popup_button_text[i], 1);
				fn_set_ui_object_drawable[popup_button_bar[i]->type](popup_button_bar[i], 1);
			}
			else
			{
				fn_set_ui_object_highlighted[popup_button_text[i]->type](popup_button_text[i], 0);
				fn_set_ui_object_drawable[popup_button_bar[i]->type](popup_button_bar[i], 0);
			}
		}
	}
}
