/* \fr3\source\ui\ui_scrns\ui_ntser.c: the network search screen (UI\NTSER.UI): searching for (or creating) a network session,
   with a row of pulsing loading bar graphics. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <rgb.h>
#include <gamepool.h>
#include <screen.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <network.h>
#include <ui_init.h>
#include <ui_msgbx.h>

extern int get_gameflow_current_ui_module_type(void);
extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern void *get_network_race_session(void);
extern void *create_game_texture_graphic_from_collection(int pool, void *collection, char *name);
extern void draw_texture_graphic_alpha_test_virtual(float x1, float y1, float x2, float y2, int a, int alpha, void *graphic, RGB_COLOUR colour);
extern void draw_texture_graphic_virtual(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern void reset_net_menu_current_button(void);

void net_search_screen_notify_function(UI_OBJECT *obj, int arg);
void net_search_sign_select_function(UI_OBJECT *obj, int arg);
void net_search_update(void);
void net_search_set_up_screen(void);
void net_search_draw_loading_bar(void);
void net_search_load_graphics(void);
void net_search_free_graphics(void);
void net_search_draw_function(UI_OBJECT *obj, int arg);
int net_search_check_session(void);
void net_search_error_function(UI_OBJECT *obj, int arg);
void net_search_host_draw_function(UI_OBJECT *obj, int arg);

UI_OBJECT *net_search_screen = 0;
void *net_search_graphics = 0;
void *net_search_loading_bar = 0;
void *net_search_loading_bar2 = 0;
float net_search_fade = 0;
NETWORK_SESSION_SEARCH *net_search;

// FUNCTION: 0x4cd270
void initialise_ui_net_search_screens(void)
{
	UI_OBJECT *sign;

	net_search_screen = get_screen_ui_object(L"UI\\NTSER.UI");
	fn_set_ui_object_function[net_search_screen->type](net_search_screen, net_search_screen_notify_function);
	fn_set_ui_object_notify_on[net_search_screen->type](net_search_screen, 3);
	sign = get_ui_object(net_search_screen, L"SIGHN_GRAPHIC");
	fn_set_ui_object_function[sign->type](sign, net_search_sign_select_function);
}

// FUNCTION: 0x4cd2d0
UI_OBJECT *get_ui_net_search_screen(void)
{
	return net_search_screen;
}

// FUNCTION: 0x4cd2e0
void net_search_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
	{
		net_search_free_graphics();
		set_back_event_function_ptr(0);
		if (is_a_popup_active())
			deactivate_a_popup_box();
	}
	else
	{
		net_search_set_up_screen();
		set_back_event_function_ptr(net_search_update);
		set_ui_selected_object(get_ui_object(net_search_screen, L"SIGHN_GRAPHIC"));
	}
}

// FUNCTION: 0x4cd330
void net_search_sign_select_function(UI_OBJECT *obj, int arg)
{
	ui_select_sound_effect = 0;
}

// FUNCTION: 0x4cd340
void net_search_update(void)
{
}

// FUNCTION: 0x4cd350
void net_search_set_up_screen(void)
{
	int type = get_gameflow_current_ui_module_type();
	UI_OBJECT *obj;

	switch (type)
	{
		case 0x25:
		case 0x27:
			net_search = get_network_race_search();
			if (net_search)
				start_network_session_search(net_search);
			obj = get_ui_object(net_search_screen, L"SEARCHING_TXT");
			fn_set_ui_object_text[obj->type](obj, get_text(0x3dd));
			if (type == 0x25)
				fn_set_ui_object_text[obj->type](obj, get_text(0x553));
			fn_set_ui_object_draw_function[net_search_screen->type](net_search_screen, net_search_draw_function);
			break;
		case 0x29:
			obj = get_ui_object(net_search_screen, L"SEARCHING_TXT");
			fn_set_ui_object_text[obj->type](obj, get_text(0x553));
			fn_set_ui_object_draw_function[net_search_screen->type](net_search_screen, net_search_host_draw_function);
			break;
		default:
#line 385 "\fr3\source\ui\ui_scrns\ui_ntser.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_ntser.c : Not a valid UI State to enter this screen.");
			break;
	}
	obj = get_ui_object(net_search_screen, L"SEARCHING_TXT");
	fn_set_ui_object_font_colour_end[obj->type](obj, 0xff, 0xf9, 0x87, 0xff);
	fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, 2);
	net_search_load_graphics();
	reset_time_values(net_search_screen);
}

// FUNCTION: 0x4cd4a0
void net_search_draw_loading_bar(void)
{
	int i;
	int width;
	int height;
	float bar_width;
	float bar_height;
	RGB_COLOUR colour;
	float x;

	get_texture_graphic_source_dimensions(net_search_loading_bar2, &width, &height);
	bar_width = (float)width / (float)get_screen_width(main_screen);
	bar_height = (float)height / (float)get_screen_height(main_screen);
	x = (1.0f - bar_width * 6.0f) * 0.5f;
	for (i = 0; i < 6; i++)
	{
		float t = net_search_fade - (float)i * 0.05f;
		float x2;
		float y2;
		int value;

		colour.r = 0x80;
		colour.g = 0x0a;
		colour.b = 0;
		colour.a = 0xff;
		if (t < 0)
			t = 0;
		t *= 2.2222223f;
		t = t < 0 ? 0 : t > 1.0f ? 1.0f : t;
		x2 = x + bar_width;
		y2 = bar_height + 0.558709f;
		value = (int)(t * 255.0f);
		value = 255 - value;
		if (value > 100)
			draw_texture_graphic_alpha_test_virtual(x, 0.558709f, x2, y2, 5, value, net_search_loading_bar, colour);
		else
		{
			colour.a = value * 2;
			draw_texture_graphic_virtual(x, 0.558709f, x2, y2, net_search_loading_bar2, colour);
		}
		x += bar_width;
	}
	net_search_fade += 0.016666668f;
	if (net_search_fade > 0.75)
		net_search_fade = -0.05f;
}

// FUNCTION: 0x4cd670
void net_search_load_graphics(void)
{
	net_search_graphics = create_texture_graphic_collection(get_game_memory_pool(0x46), "graphics\\loading\\graphics", -1, 1);
	net_search_loading_bar = create_game_texture_graphic_from_collection(0x46, net_search_graphics, "_LOADBAR");
	net_search_loading_bar2 = create_game_texture_graphic_from_collection(0x46, net_search_graphics, "_LOADBR2");
}

// FUNCTION: 0x4cd6d0
void net_search_free_graphics(void)
{
	if (net_search_loading_bar)
	{
		destroy_texture_graphic(net_search_loading_bar);
		net_search_loading_bar = 0;
	}
	if (net_search_loading_bar2)
	{
		destroy_texture_graphic(net_search_loading_bar2);
		net_search_loading_bar2 = 0;
	}
	if (net_search_graphics)
	{
		destroy_texture_graphic_collection(net_search_graphics);
		net_search_graphics = 0;
	}
}

// FUNCTION: 0x4cd730
void net_search_draw_function(UI_OBJECT *obj, int arg)
{
	net_search = get_network_race_search();
	if (net_search)
	{
		if (get_network_session_search_state(net_search) == 5)
		{
			fn_set_ui_object_draw_function[obj->type](obj, 0);
			if (net_search_check_session())
			{
				set_back_event_function_ptr(0);
				set_game_flow_ui_module_state(2);
			}
		}
		net_search_draw_loading_bar();
	}
	else
	{
		fn_set_ui_object_draw_function[obj->type](obj, 0);
		set_back_event_function_ptr(0);
		set_game_flow_ui_module_state(2);
	}
}

// FUNCTION: 0x4cd7a0
int net_search_check_session(void)
{
	if (get_network_session_search_number_of_sessions(net_search))
		return 1;
	activate_a_popup_box(get_text(0x3df), 0, net_search_error_function, 1);
	return 0;
}

// FUNCTION: 0x4cd7e0
void net_search_error_function(UI_OBJECT *obj, int arg)
{
	deactivate_a_popup_box();
	set_back_event_function_ptr(0);
	reset_net_menu_current_button();
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4cd800
void net_search_host_draw_function(UI_OBJECT *obj, int arg)
{
	if (get_network_state() == 5)
	{
		fn_set_ui_object_draw_function[obj->type](obj, 0);
		set_back_event_function_ptr(0);
		set_game_flow_ui_module_state(2);
	}
	if (get_network_race_session())
		net_search_draw_loading_bar();
	else
	{
		fn_set_ui_object_draw_function[obj->type](obj, 0);
		activate_a_popup_box(get_text(0x590), 0, net_search_error_function, 1);
		net_search_draw_loading_bar();
	}
}
