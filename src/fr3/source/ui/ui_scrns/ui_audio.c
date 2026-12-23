/* \fr3\source\ui\ui_scrns\ui_audio.c: the audio settings screen (UI\AUDIO.UI): a slider for each volume, changed with the arrows. The
   buttons for the audio output and the soundtrack are hidden. Names from FR2 and ours. Original range 0x4a7b20-0x4a8c27. */

#include <math.h>
#include <debug.h>
#include <safestr.h>
#include <screen.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define NUM_AUDIO_BUTTONS 7
#define NUM_AUDIO_SLIDERS 4
#define AUDIO_BUTTON_ENGINE 1
#define AUDIO_BUTTON_SPEECH 2
#define AUDIO_BUTTON_INGAME_MUSIC 3
#define AUDIO_BUTTON_MENU_MUSIC 4
#define AUDIO_BUTTON_AUDIO_OUTPUT 5
#define AUDIO_BUTTON_SOUNDTRACK 6

#define MAX_VOLUME 10.0f

/* the driver profile's volumes */
#define VOLUME_OPTION_MUSIC_INGAME 2
#define VOLUME_OPTION_MUSIC_FRONTEND 3
#define VOLUME_OPTION_SOUND_EFFECTS 4
#define VOLUME_OPTION_SPEECH 5

extern int func_49c960(void);
extern void func_49ca30(int x);
extern void set_driver_profile_volume(int option, float volume);
extern float get_driver_profile_volume(int option);
extern int get_driver_profile_sound_output_type(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a2fd0(UI_OBJECT *value, UI_OBJECT *button);
extern void func_4a3190(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right);
extern void func_4a33a0(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right, int gap);
extern void set_application_sound_effects_volume(float volume);
extern void set_application_menu_music_volume(float volume);
extern void set_application_volumes(void);

void audio_screen_notify_function(UI_OBJECT *obj, int arg);
void audio_button_highlighted_function(UI_OBJECT *obj, int arg);
void audio_screen_update(void);
void audio_select_function(UI_OBJECT *obj, int arg);
void audio_save_data_and_exit(UI_OBJECT *obj, int arg);
void get_audio_button_value(int button_id);
void increase_audio_button_value(int button_id);
void decrease_audio_button_value(int button_id);
void set_audio_slider(int button_id, int value);
void update_audio_button_value(int button_id);
void get_audio_value_name(int button_id, wchar_t *name);
UI_OBJECT *get_audio_value_object(int button_id);
void set_audio_slider_colour(int button_id);
void initialise_audio_sliders(void);
void initialise_audio_slider(int button_id);
void set_audio_screen_layout(void);

wchar_t *audio_button_ids[NUM_AUDIO_BUTTONS] = {L"Invalid", L"ENGINE", L"SPEECH", L"INGAMEMUSIC", L"MENUMUSIC", L"AUDIOOUTPUT",
	L"SOUNDTRACK"};
UI_OBJECT *audio_menu_bar = 0;
UI_OBJECT *audio_left_arrow = 0;
UI_OBJECT *audio_right_arrow = 0;
UI_OBJECT *ui_audio_options_screen = 0;
int audio_current_button = -1;
int audio_button_values[NUM_AUDIO_BUTTONS];					/* the volumes from 0 to 10 */
UI_OBJECT *audio_button_slider[NUM_AUDIO_BUTTONS];						/* a slider, or a text for the last two */
UI_OBJECT *audio_option_button[NUM_AUDIO_BUTTONS];

// FUNCTION: 0x4a7b20
void initialise_ui_audio_options_screens(void)
{
	int i;

	ui_audio_options_screen = get_screen_ui_object(L"UI\\AUDIO.UI");
	fn_set_ui_object_notify_on[ui_audio_options_screen->type](ui_audio_options_screen, 3);
	fn_set_ui_object_function[ui_audio_options_screen->type](ui_audio_options_screen, audio_screen_notify_function);
	audio_menu_bar = get_ui_object(ui_audio_options_screen, L"MENUBAR");
	audio_left_arrow = get_ui_object(ui_audio_options_screen, L"LEFTARROW");
	audio_right_arrow = get_ui_object(ui_audio_options_screen, L"RIGHTARROW");
	for (i = 1; i < NUM_AUDIO_BUTTONS; i++)
	{
		audio_button_values[i] = 0;
		audio_option_button[i] = get_ui_object(ui_audio_options_screen, audio_button_ids[i]);
		audio_button_slider[i] = get_audio_value_object(i);
		fn_set_ui_object_item_number[audio_option_button[i]->type](audio_option_button[i], i);
		fn_set_ui_object_function[audio_option_button[i]->type](audio_option_button[i], audio_select_function);
		fn_set_ui_object_highlighted_function[audio_option_button[i]->type](audio_option_button[i], audio_button_highlighted_function);
	}
	initialise_audio_sliders();
}

// FUNCTION: 0x4a7c20
void audio_screen_notify_function(UI_OBJECT *obj, int arg)
{
	int i;

	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		initialise_audio_sliders();
		get_ui_object(ui_audio_options_screen, L"MOVINGWINDOW");
		for (i = 1; i < NUM_AUDIO_BUTTONS; i++)
			get_audio_button_value(i);
		fn_set_ui_object_drawable[audio_option_button[AUDIO_BUTTON_AUDIO_OUTPUT]->type](audio_option_button[AUDIO_BUTTON_AUDIO_OUTPUT], 0);
		fn_set_ui_object_drawable[audio_button_slider[AUDIO_BUTTON_AUDIO_OUTPUT]->type](audio_button_slider[AUDIO_BUTTON_AUDIO_OUTPUT], 0);
		fn_set_ui_object_drawable[audio_option_button[AUDIO_BUTTON_SOUNDTRACK]->type](audio_option_button[AUDIO_BUTTON_SOUNDTRACK], 0);
		fn_set_ui_object_drawable[audio_button_slider[AUDIO_BUTTON_SOUNDTRACK]->type](audio_button_slider[AUDIO_BUTTON_SOUNDTRACK], 0);
		if (audio_current_button == -1)
			audio_current_button = AUDIO_BUTTON_ENGINE;
		set_ui_selected_object(audio_option_button[audio_current_button]);
		func_4a2980(obj, 0x1af, 0, 1);
		set_audio_screen_layout();
		audio_screen_update();
		fn_set_ui_object_x_start[audio_menu_bar->type](audio_menu_bar, fn_get_ui_object_x_end[audio_menu_bar->type](audio_menu_bar));
		fn_set_ui_object_y_start[audio_menu_bar->type](audio_menu_bar, fn_get_ui_object_y_end[audio_menu_bar->type](audio_menu_bar));
		fn_set_ui_object_x_start[audio_left_arrow->type](audio_left_arrow,
			fn_get_ui_object_x_end[audio_left_arrow->type](audio_left_arrow));
		fn_set_ui_object_y_start[audio_left_arrow->type](audio_left_arrow,
			fn_get_ui_object_y_end[audio_left_arrow->type](audio_left_arrow));
		fn_set_ui_object_x_start[audio_right_arrow->type](audio_right_arrow,
			fn_get_ui_object_x_end[audio_right_arrow->type](audio_right_arrow));
		fn_set_ui_object_y_start[audio_right_arrow->type](audio_right_arrow,
			fn_get_ui_object_y_end[audio_right_arrow->type](audio_right_arrow));
		set_back_event_function_ptr(audio_save_data_and_exit);
	}
	else
	{
		set_back_event_function_ptr(0);
		set_application_volumes();
	}
}

// FUNCTION: 0x4a7dd0
UI_OBJECT *get_ui_audio_options_screen(void)
{
	return ui_audio_options_screen;
}

// FUNCTION: 0x4a7de0
void audio_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);
	int type;
	UI_OBJECT *icon;
	float icon_x;
	float gap;
	float width;

	audio_current_button = button_id;
	type = obj->type;
	if (arg)
	{
		int *direction = (int *)arg;			/* 2 left, 3 right */

		if (*direction == 3)
			increase_audio_button_value(button_id);
		else if (*direction == 2)
			decrease_audio_button_value(button_id);
		if (type == 5)
			func_4a2fd0(audio_button_slider[button_id], audio_option_button[button_id]);
		switch (button_id)
		{
			case AUDIO_BUTTON_ENGINE:
				set_application_sound_effects_volume(audio_button_values[button_id] * 0.1f);
				break;
			case AUDIO_BUTTON_MENU_MUSIC:
				set_application_menu_music_volume(audio_button_values[button_id] * 0.1f);
				break;
		}
	}
	audio_screen_update();
	fn_set_ui_object_x_start[audio_menu_bar->type](audio_menu_bar, fn_get_ui_object_x_end[audio_menu_bar->type](audio_menu_bar));
	fn_set_ui_object_y_start[audio_menu_bar->type](audio_menu_bar, fn_get_ui_object_y_end[audio_menu_bar->type](audio_menu_bar));
	icon = get_ui_object(ui_audio_options_screen, L"MENUBAR_ICON");
	icon_x = fn_get_ui_object_virtual_x[icon->type](icon);
	gap = (fn_get_ui_object_virtual_y_size[audio_menu_bar->type](audio_menu_bar) -
		fn_get_ui_object_virtual_y_size[audio_left_arrow->type](audio_left_arrow)) * 0.5f;
	fn_set_ui_object_y_start[audio_left_arrow->type](audio_left_arrow,
		fn_get_ui_object_y_end[audio_menu_bar->type](audio_menu_bar) + gap);
	fn_set_ui_object_y_start[audio_right_arrow->type](audio_right_arrow,
		fn_get_ui_object_y_end[audio_menu_bar->type](audio_menu_bar) + gap);
	width = fn_get_ui_object_x_end[audio_right_arrow->type](audio_right_arrow) +
		fn_get_ui_object_x_size_end[audio_right_arrow->type](audio_right_arrow) - 1.0f;
	fn_set_ui_object_y_end[audio_left_arrow->type](audio_left_arrow, fn_get_ui_object_y_end[obj->type](obj) + gap);
	fn_set_ui_object_y_end[audio_right_arrow->type](audio_right_arrow, fn_get_ui_object_y_end[obj->type](obj) + gap);
	fn_set_ui_object_x_end[audio_menu_bar->type](audio_menu_bar, width + icon_x);
	fn_set_ui_object_y_end[audio_menu_bar->type](audio_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(audio_left_arrow);
	reset_position_time_values(audio_right_arrow);
	reset_position_time_values(audio_menu_bar);
}

// FUNCTION: 0x4a8050
void audio_screen_update(void)
{
	int i;

	for (i = 1; i < NUM_AUDIO_BUTTONS; i++)
	{
		int type = audio_button_slider[i]->type;

		if (type == 5)
		{
			get_ui_selected_object();
			func_4a2fd0(audio_button_slider[i], audio_option_button[i]);
			fn_set_ui_object_font_type[audio_button_slider[i]->type](audio_button_slider[i], 2);
		}
		else
			set_audio_slider_colour(i);
		update_audio_button_value(i);
		if (get_ui_selected_object() == audio_option_button[i])
		{
			float x = fn_get_ui_object_x_end[audio_right_arrow->type](audio_right_arrow);

			if (type == 5)
				func_4a3190(audio_button_slider[i], audio_left_arrow, audio_right_arrow);
			else
				func_4a33a0(audio_button_slider[i], audio_left_arrow, audio_right_arrow, 5);
			fn_set_ui_object_x_start[audio_right_arrow->type](audio_right_arrow, x);
		}
	}
}

// FUNCTION: 0x4a8130
void audio_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	ui_select_sound_effect = 9;
}

// FUNCTION: 0x4a8150
void audio_save_data_and_exit(UI_OBJECT *obj, int arg)
{
	add_ui_data_item_float(get_ui_data_output_ptr(), 0x38, audio_button_values[AUDIO_BUTTON_ENGINE] * 0.1f);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0x3e, audio_button_values[AUDIO_BUTTON_SPEECH] * 0.1f);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0x3b, audio_button_values[AUDIO_BUTTON_MENU_MUSIC] * 0.1f);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0x3a, audio_button_values[AUDIO_BUTTON_INGAME_MUSIC] * 0.1f);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x3c, audio_button_values[AUDIO_BUTTON_AUDIO_OUTPUT]);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x3d, audio_button_values[AUDIO_BUTTON_SOUNDTRACK]);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4a8230
void get_audio_button_value(int button_id)
{
	switch (button_id)
	{
		case AUDIO_BUTTON_ENGINE:
			audio_button_values[button_id] = (int)floor(get_driver_profile_volume(VOLUME_OPTION_SOUND_EFFECTS) * 10.0f + 0.5f);
			break;
		case AUDIO_BUTTON_MENU_MUSIC:
			audio_button_values[button_id] = (int)floor(get_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND) * 10.0f + 0.5f);
			break;
		case AUDIO_BUTTON_SPEECH:
			audio_button_values[button_id] = (int)floor(get_driver_profile_volume(VOLUME_OPTION_SPEECH) * 10.0f + 0.5f);
			break;
		case AUDIO_BUTTON_AUDIO_OUTPUT:
			audio_button_values[button_id] = get_driver_profile_sound_output_type();
			break;
		case AUDIO_BUTTON_SOUNDTRACK:
			audio_button_values[button_id] = 0;
			break;
		case AUDIO_BUTTON_INGAME_MUSIC:
			audio_button_values[button_id] = (int)floor(get_driver_profile_volume(VOLUME_OPTION_MUSIC_INGAME) * 10.0f + 0.5f);
			break;
		default:
#line 610 "\fr3\source\ui\ui_scrns\ui_audio.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandled audio button enum for retrieving data");
			break;
	}
}

// FUNCTION: 0x4a82f0
void increase_audio_button_value(int button_id)
{
	float new_music_volume;
	float effects_value;
	float music_value;
	float volume;
	float limited_effects_value;
	float new_effects_volume;

	switch (button_id)
	{
		case AUDIO_BUTTON_ENGINE:
		case AUDIO_BUTTON_SPEECH:
			if ((float)audio_button_values[button_id] < MAX_VOLUME)
				play_application_2d_sound_effect(8);
			audio_button_values[button_id]++;
			if (audio_button_values[button_id] < 0)
				new_effects_volume = 0;
			else
			{
				effects_value = audio_button_values[button_id];
				if (effects_value > MAX_VOLUME)
					limited_effects_value = MAX_VOLUME;
				else
					limited_effects_value = effects_value;
				new_effects_volume = limited_effects_value;
			}
			audio_button_values[button_id] = (int)new_effects_volume;
			break;
		case AUDIO_BUTTON_INGAME_MUSIC:
		case AUDIO_BUTTON_MENU_MUSIC:
			if ((float)audio_button_values[button_id] < MAX_VOLUME)
				play_application_2d_sound_effect(8);
			audio_button_values[button_id]++;
			if (audio_button_values[button_id] < 0)
				new_music_volume = 0;
			else
			{
				music_value = audio_button_values[button_id];
				new_music_volume = music_value > MAX_VOLUME ? MAX_VOLUME : music_value;
			}
			audio_button_values[button_id] = (int)new_music_volume;
			volume = audio_button_values[button_id] * 0.1f;
			func_49ca30(1);
			set_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND, volume);
			break;
		case AUDIO_BUTTON_AUDIO_OUTPUT:
		case AUDIO_BUTTON_SOUNDTRACK:
			break;
		default:
#line 723 "\fr3\source\ui\ui_scrns\ui_audio.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown button type %d", button_id);
			break;
	}
}

// FUNCTION: 0x4a8490
void decrease_audio_button_value(int button_id)
{
	float volume;
	float new_music_volume;
	float limited_music_value;
	float music_value;

	switch (button_id)
	{
		case AUDIO_BUTTON_ENGINE:
		case AUDIO_BUTTON_SPEECH:
			if (audio_button_values[button_id] > 0)
				play_application_2d_sound_effect(8);
			audio_button_values[button_id]--;
			audio_button_values[button_id] = (int)CLAMP(audio_button_values[button_id], 0, MAX_VOLUME);
			break;
		case AUDIO_BUTTON_INGAME_MUSIC:
		case AUDIO_BUTTON_MENU_MUSIC:
			if (audio_button_values[button_id] > 0)
				play_application_2d_sound_effect(8);
			audio_button_values[button_id]--;
			if (audio_button_values[button_id] < 0)
				new_music_volume = 0;
			else
			{
				music_value = audio_button_values[button_id];
				if (music_value > MAX_VOLUME)
					limited_music_value = MAX_VOLUME;
				else
					limited_music_value = music_value;
				new_music_volume = limited_music_value;
			}
			audio_button_values[button_id] = (int)new_music_volume;
			volume = audio_button_values[button_id];
			volume = volume / MAX_VOLUME;
			func_49ca30(1);
			set_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND, volume);
			break;
		case AUDIO_BUTTON_AUDIO_OUTPUT:
		case AUDIO_BUTTON_SOUNDTRACK:
			break;
		default:
#line 834 "\fr3\source\ui\ui_scrns\ui_audio.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown button type %d", button_id);
			break;
	}
}

// FUNCTION: 0x4a8600
void set_audio_slider(int button_id, int value)
{
	UI_OBJECT *background = fn_get_ui_object_child[audio_button_slider[button_id]->type](audio_button_slider[button_id]);
	UI_OBJECT *bar = fn_get_ui_object_child[background->type](background);
	UI_OBJECT *slider;
	float x_size;
	float x;
	float size;
	float steps = 10.0f;

	x_size = value * 0.1f;
	fn_set_ui_object_x_size[bar->type](bar, x_size);
	slider = fn_get_ui_object_next[background->type](background);
	size = fn_get_ui_object_virtual_x_size[slider->type](slider);
	x = (1.0f - size) * (value / steps);
	fn_set_ui_object_x[slider->type](slider, x);
}

// FUNCTION: 0x4a86a0
void update_audio_button_value(int button_id)
{
	wchar_t text[64];

	switch (button_id)
	{
		case AUDIO_BUTTON_ENGINE:
		case AUDIO_BUTTON_SPEECH:
		case AUDIO_BUTTON_INGAME_MUSIC:
		case AUDIO_BUTTON_MENU_MUSIC:
			set_audio_slider(button_id, audio_button_values[button_id]);
			break;
		case AUDIO_BUTTON_AUDIO_OUTPUT:
			break;
		case AUDIO_BUTTON_SOUNDTRACK:
			safe_swprintf(text, 64, L"%s", L"DEFAULT");
			fn_set_ui_object_text[audio_button_slider[button_id]->type](audio_button_slider[button_id], text);
			break;
		default:
#line 1079 "\fr3\source\ui\ui_scrns\ui_audio.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_audio.c: unhandled button in screen_update()");
			break;
	}
}

// FUNCTION: 0x4a8730
void get_audio_value_name(int button_id, wchar_t *name)
{
	if (button_id < AUDIO_BUTTON_AUDIO_OUTPUT)
		safe_swprintf(name, 32, L"%s%s", audio_button_ids[button_id], L"_SLIDER_BAR");
	else
		safe_swprintf(name, 32, L"%s%s", audio_button_ids[button_id], L"VALUE");
}

// FUNCTION: 0x4a8780
UI_OBJECT *get_audio_value_object(int button_id)
{
	wchar_t name[32];

	get_audio_value_name(button_id, name);
	return get_ui_object(ui_audio_options_screen, name);
}

// FUNCTION: 0x4a87b0
void set_audio_slider_colour(int button_id)
{
	UI_OBJECT *background = fn_get_ui_object_child[audio_button_slider[button_id]->type](audio_button_slider[button_id]);
	UI_OBJECT *slider = fn_get_ui_object_next[background->type](background);
	UI_OBJECT *selected = get_ui_selected_object();
	UI_OBJECT *button = audio_option_button[button_id];

	fn_set_ui_object_colour[slider->type](slider, 0xff, 0xff, 0xff, 0xff);
	if (button == selected)
		fn_set_ui_object_colour[slider->type](slider, 0xff, 0xff, 0x66, 0xff);
}

// FUNCTION: 0x4a8840
void initialise_audio_sliders(void)
{
	int i;

	for (i = 1; i < AUDIO_BUTTON_AUDIO_OUTPUT; i++)
		initialise_audio_slider(i);
}

// FUNCTION: 0x4a8860
void initialise_audio_slider(int button_id)
{
	UI_OBJECT *obj = get_audio_value_object(button_id);
	UI_OBJECT *background = fn_get_ui_object_child[obj->type](obj);
	UI_OBJECT *slider = fn_get_ui_object_next[background->type](background);

	get_screen_width(main_screen);
	get_screen_height(main_screen);
	fn_set_ui_object_virtual_x_size[obj->type](obj, 179.0f / 640.0f);
	fn_set_ui_object_virtual_y_size[obj->type](obj, 20.0f / 480.0f);
	fn_set_ui_object_x[background->type](background, 0.030726258f);
	fn_set_ui_object_y[background->type](background, 0.275f);
	fn_set_ui_object_x[slider->type](slider, 0.0f);
	fn_set_ui_object_y[slider->type](slider, 0.0f);
}

// FUNCTION: 0x4a8900
void set_audio_screen_layout(void)
{
	UI_OBJECT *title = get_ui_object(ui_audio_options_screen, L"TITLE");
	UI_OBJECT *strip = get_ui_object(ui_audio_options_screen, L"IN_GAME_DARK_STRIP");
	UI_OBJECT *back_icon = get_ui_object(ui_audio_options_screen, L"BACK_ICON");
	UI_OBJECT *back_text = get_ui_object(ui_audio_options_screen, L"BACK_TEXT");
	UI_OBJECT *obj;
	wchar_t name[128];
	int i;

	if (func_49c960())
	{
		fn_set_ui_object_clear[ui_audio_options_screen->type](ui_audio_options_screen, 1);
		fn_set_ui_object_texture_graphic_enum[ui_audio_options_screen->type](ui_audio_options_screen, 0);
		fn_set_ui_object_drawable[title->type](title, 0);
		fn_set_ui_object_drawable[strip->type](strip, 1);
		for (i = 1; i < NUM_AUDIO_BUTTONS; i++)
		{
			fn_set_ui_object_font_colour[audio_option_button[i]->type](audio_option_button[i], 0x9b, 0x9b, 0x9b, 0xff);
			fn_set_ui_object_highlighted_font_colour[audio_option_button[i]->type](audio_option_button[i], 0xce, 0xce, 0xce, 0xff);
		}
		for (i = 0; i < NUM_AUDIO_SLIDERS; i++)
		{
			safe_swprintf(name, 128, L"%s_SLIDER_BAR_VALUE", fn_get_ui_object_id[audio_option_button[i + 1]->type](audio_option_button[i + 1]));
			obj = get_ui_object(ui_audio_options_screen, name);
			fn_set_ui_object_colour[obj->type](obj, 0xce, 0xce, 0xce, 0xff);
			safe_swprintf(name, 128, L"%s_SLIDER_BAR_BKGND", fn_get_ui_object_id[audio_option_button[i + 1]->type](audio_option_button[i + 1]));
			obj = get_ui_object(ui_audio_options_screen, name);
			fn_set_ui_object_colour[obj->type](obj, 0x9b, 0x9b, 0x9b, 0xff);
		}
		fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.627573f);
		fn_set_ui_object_virtual_y[back_text->type](back_text, 0.606297f);
		fn_set_ui_object_font_colour[back_text->type](back_text, 0xcc, 0xcc, 0xcc, 0xff);
	}
	else
	{
		fn_set_ui_object_colour[ui_audio_options_screen->type](ui_audio_options_screen, 0xff, 0xff, 0xff, 0xff);
		fn_set_ui_object_texture_graphic_enum[ui_audio_options_screen->type](ui_audio_options_screen,
			get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\BKGNDS\\FAIRLAN4.PSD"));
		fn_set_ui_object_drawable[title->type](title, 1);
		fn_set_ui_object_drawable[strip->type](strip, 0);
		for (i = 0; i < NUM_AUDIO_SLIDERS; i++)
		{
			safe_swprintf(name, 128, L"%s_SLIDER_BAR_VALUE", fn_get_ui_object_id[audio_option_button[i + 1]->type](audio_option_button[i + 1]));
			obj = get_ui_object(ui_audio_options_screen, name);
			fn_set_ui_object_colour[obj->type](obj, 0x32, 0x32, 0x32, 0xff);
			safe_swprintf(name, 128, L"%s_SLIDER_BAR_BKGND", fn_get_ui_object_id[audio_option_button[i + 1]->type](audio_option_button[i + 1]));
			obj = get_ui_object(ui_audio_options_screen, name);
			fn_set_ui_object_colour[obj->type](obj, 0x32, 0x32, 0x32, 0x66);
		}
		fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.70625f);
		fn_set_ui_object_virtual_y[back_text->type](back_text, 0.685417f);
		fn_set_ui_object_font_colour[back_text->type](back_text, 0, 0, 0, 0xff);
	}
}
