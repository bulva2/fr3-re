/* \fr3\source\ui\ui_scrns\ui_instr.c: the instructions screen (UI\INSTR.UI): what to do in the next event and how difficult it
   is to be; for a Ford challenge also the car and what can be won, as 3D models. It's shown from the pause menu too. Names are
   FR2's, except those of the models. */

#include <safestr.h>
#include <debug.h>
#include <linklist.h>
#include <gametype.h>
#include <db_game.h>
#include <parser.h>
#include <gameflow.h>
#include <translat.h>
#include <as_spch.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_3d.h>
#include "../../database/db_car.h"
#include <ui_funcs.h>

#define NUM_DIFFICULTY_LEVELS 4 /* 1 to 3 are used */

extern int get_gameflow_ford_racing_type(void);										/* type of the Ford challenge */
extern LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void);						/* selected game type */
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player);				/* selected car */
extern int get_player_race_running(void);										/* is a race running? */
extern int get_game_skill_level(void);										/* difficulty level */
extern DATABASE_CAR *get_selected_challenge_car(void);								/* car of the selected challenge */

void instructions_screen_notify_function(UI_OBJECT *obj, int arg);
void instructions_button_highlighted_function(UI_OBJECT *obj, int arg);
void instructions_select_function(UI_OBJECT *obj, int arg);
void initialise_instructions_models(void);
void update_instructions_models(void);
void turn_instructions_model(UI_3D_OBJECT *object);
void setup_instructions_models(int show_spray_can);

UI_OBJECT *ui_instructions_screen = 0;
static UI_OBJECT *race_button;
static UI_OBJECT *difficulty_button;
static UI_OBJECT *difficulty_value;
static int difficulty_level;
static UI_3D_OBJECT *ui_car_model;
static UI_3D_OBJECT *ui_spray_can_model;
static UI_3D_OBJECT *ui_token_model;

// FUNCTION: 0x4b5cd0
void initialise_ui_instructions_screens(void)
{
	UI_OBJECT *icon;
	float y;

	ui_instructions_screen = get_screen_ui_object(L"UI\\INSTR.UI");
	fn_set_ui_object_function[ui_instructions_screen->type](ui_instructions_screen, instructions_screen_notify_function);
	fn_set_ui_object_notify_on[ui_instructions_screen->type](ui_instructions_screen, 3);
	race_button = get_ui_object(ui_instructions_screen, L"RACE");
	difficulty_button = get_ui_object(ui_instructions_screen, L"DIFF");
	difficulty_value = get_ui_object(ui_instructions_screen, L"DIFFNUMBER");
	fn_set_ui_object_function[race_button->type](race_button, instructions_select_function);
	fn_set_ui_object_highlighted_function[race_button->type](race_button, instructions_button_highlighted_function);
	fn_set_ui_object_function[difficulty_button->type](difficulty_button, instructions_select_function);
	fn_set_ui_object_highlighted_function[difficulty_button->type](difficulty_button, instructions_button_highlighted_function);
	icon = get_ui_object(ui_instructions_screen, L"MODEICON");
	y = fn_get_ui_object_virtual_y[icon->type](icon);
	position_ui_object_centred_on_another_ui_object(icon, ui_instructions_screen);
	fn_set_ui_object_virtual_y[icon->type](icon, y);
	initialise_instructions_models();
}

// FUNCTION: 0x4b5de0
void instructions_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		int ford_racing_type;
		UI_OBJECT *menu_bar;
		int player_race_running_flag;
		UI_OBJECT *right_arrow;
		int gameflow_type;
		UI_OBJECT *back_text;
		DATABASE_GAMEPLAY *gameplay_data;
		char filename[64];
		UI_OBJECT *icon;
		UI_OBJECT *instructions;
		UI_OBJECT *title;
		int graphic;
		UI_OBJECT *strip;
		UI_OBJECT *left_arrow;
		UI_OBJECT *selected;
		UI_OBJECT *back_icon;
		UI_OBJECT *mode_title;

		gameflow_type = get_gameflow_gameflow_type();
		ford_racing_type = get_gameflow_ford_racing_type();
		icon = get_ui_object(ui_instructions_screen, L"MODEICON");
		title = get_ui_object(ui_instructions_screen, L"MODETITLE");
		instructions = get_ui_object(ui_instructions_screen, L"INSTRUCTIONS");
		if (gameflow_type == 1)
			gameplay_data = get_database_gameplay_data(game_type_names[get_gameflow_gameplay_type()]);
		else if (gameflow_type == 2 && ford_racing_type == 2)
			gameplay_data = get_challenge_info_array_ptr(get_gameflow_current_car_element(0)->element_id)->gameplay_data;
		else
			gameplay_data = (DATABASE_GAMEPLAY *)(get_gameflow_current_mode_element() + 1);
		difficulty_level = get_game_skill_level();
		safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\COMMON\\MODEICON\\%s.PSD", gameplay_data->icon_filename);
		graphic = get_texture_graphic_enum_from_filename(filename);
		fn_set_ui_object_texture_graphic_enum[icon->type](icon, graphic);
		fn_set_ui_object_text_enum[title->type](title, gameplay_data->ingame_text);
		fn_set_ui_object_text_enum[instructions->type](instructions, gameplay_data->description_text);
		player_race_running_flag = get_player_race_running();
		mode_title = get_ui_object(ui_instructions_screen, L"MODETITLE");
		strip = get_ui_object(ui_instructions_screen, L"IN_GAME_DARK_STRIP");
		left_arrow = get_ui_object(ui_instructions_screen, L"LEFTARROW");
		right_arrow = get_ui_object(ui_instructions_screen, L"RIGHTARROW");
		back_text = get_ui_object(ui_instructions_screen, L"BACK_TEXT");
		back_icon = get_ui_object(ui_instructions_screen, L"BACK_ICON");
		if (player_race_running_flag)
		{
			initialise_screen(obj, gameplay_data->ingame_text, 0, 1);
			fn_set_ui_object_texture_graphic_enum[ui_instructions_screen->type](ui_instructions_screen, 0);
			fn_set_ui_object_clear[ui_instructions_screen->type](ui_instructions_screen, 1);
			fn_set_ui_object_font_colour[instructions->type](instructions, ui_highlighted_text_colour.r, ui_highlighted_text_colour.g,
				ui_highlighted_text_colour.b, ui_highlighted_text_colour.a);
			fn_set_ui_object_font_colour[mode_title->type](mode_title, ui_highlighted_text_colour.r, ui_highlighted_text_colour.g,
				ui_highlighted_text_colour.b, ui_highlighted_text_colour.a);
			fn_set_ui_object_drawable[strip->type](strip, 1);
			fn_set_ui_object_drawable[left_arrow->type](left_arrow, 0);
			fn_set_ui_object_drawable[right_arrow->type](right_arrow, 0);
			selected = race_button;
			fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.620798f);
			fn_set_ui_object_virtual_y[back_text->type](back_text, 0.602048f);
			fn_set_ui_object_font_colour[back_text->type](back_text, 204, 204, 204, 255);
		}
		else
		{
			initialise_screen(obj, gameplay_data->ingame_text, 1, 1);
			fn_set_ui_object_texture_graphic_enum[ui_instructions_screen->type](ui_instructions_screen,
				get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\GRADB.PSD"));
			fn_set_ui_object_clear[ui_instructions_screen->type](ui_instructions_screen, 0);
			fn_set_ui_object_font_colour[instructions->type](instructions, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b,
				ui_text_colour.a);
			fn_set_ui_object_font_colour[mode_title->type](mode_title, 0, 0, 0, 255);
			fn_set_ui_object_drawable[strip->type](strip, 0);
			fn_set_ui_object_drawable[left_arrow->type](left_arrow, 1);
			fn_set_ui_object_drawable[right_arrow->type](right_arrow, 1);
			selected = difficulty_button;
			fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.85208f);
			fn_set_ui_object_virtual_y[back_text->type](back_text, 0.833333f);
			fn_set_ui_object_font_colour[back_text->type](back_text, 0, 0, 0, 255);
		}
		fn_set_ui_object_drawable[race_button->type](race_button, !player_race_running_flag);
		fn_set_ui_object_drawable[difficulty_button->type](difficulty_button, !player_race_running_flag);
		fn_set_ui_object_drawable[difficulty_value->type](difficulty_value, !player_race_running_flag);
		set_ui_selected_object(selected);
		menu_bar = get_ui_object(ui_instructions_screen, L"MENUBAR");
		fn_set_ui_object_drawable[menu_bar->type](menu_bar, !player_race_running_flag);
		title = get_ui_object(ui_instructions_screen, L"TITLE");
		fn_set_ui_object_drawable[title->type](title, !player_race_running_flag);
		update_instructions_models();
	}
	else
	{
		reset_ui_3d_object(ui_car_model);
		reset_ui_3d_object(ui_spray_can_model);
		reset_ui_3d_object(ui_token_model);
	}
}

// FUNCTION: 0x4b6240
UI_OBJECT *get_ui_instructions_screen(void)
{
	return ui_instructions_screen;
}

// FUNCTION: 0x4b6250
void instructions_select_function(UI_OBJECT *obj, int arg)
{
	if (get_player_race_running())
	{
		ui_select_sound_effect = 9;
	}
	else if (obj == race_button)
	{
		reset_ui_3d_object(ui_car_model);
		reset_ui_3d_object(ui_spray_can_model);
		reset_ui_3d_object(ui_token_model);
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x1c, difficulty_level);
		set_game_flow_ui_module_state(2);
		play_application_direct_speech(0xca);
	}
	else
	{
		reset_ui_object(obj);
		ui_select_sound_effect = 0x10;
		set_ui_selected_object(race_button);
	}
}

// FUNCTION: 0x4b62e0
void instructions_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	wchar_t buffer[32];
	DATABASE_CAR *car;

	if (obj == difficulty_button)
	{
		if (arg)
		{
			int *direction = (int *)arg;

			if (*direction == 3 || *direction == 2)
			{
				if (*direction == 3)
					difficulty_level++;
				else if (*direction == 2)
					difficulty_level--;
				if (difficulty_level >= NUM_DIFFICULTY_LEVELS)
					difficulty_level = 1;
				else if (difficulty_level <= 0)
					difficulty_level = NUM_DIFFICULTY_LEVELS - 1;
				play_application_2d_sound_effect(8);
			}
		}
		else
			initialise_help_bar_system(ui_instructions_screen, 0x60e);
	}
	else if (!arg)
		initialise_help_bar_system(ui_instructions_screen, 0x60f);
	switch (difficulty_level)
	{
		case 1:
			safe_swprintf(buffer, 32, get_text(0x10d));
			set_ui_3d_object_translucency(ui_spray_can_model, 1, 45);
			set_ui_3d_object_translucency(ui_token_model, 1, 35);
			break;
		case 3:
			safe_swprintf(buffer, 32, get_text(0x10e));
			set_ui_3d_object_translucency(ui_spray_can_model, 0, 255);
			set_ui_3d_object_translucency(ui_token_model, 0, 255);
			break;
		case 2:
			safe_swprintf(buffer, 32, get_text(0x10f));
			set_ui_3d_object_translucency(ui_spray_can_model, 0, 255);
			set_ui_3d_object_translucency(ui_token_model, 1, 35);
			break;
		default:
#line 478 "\fr3\source\ui\ui_scrns\ui_instr.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("invalid skill level to get text for %d", difficulty_level);
			break;
	}
	car = get_selected_challenge_car();
	if (car && car->number_of_liveries <= 1)
		set_ui_3d_object_translucency(ui_spray_can_model, 1, 0);
	fn_set_ui_object_text[difficulty_value->type](difficulty_value, buffer);
	set_ui_object_in_sync_with_button(difficulty_value, difficulty_button);
	if (obj == difficulty_button)
		move_menubar(ui_instructions_screen, difficulty_value, 1, 1, 1);
	else
		move_menubar(ui_instructions_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4b6520
void initialise_instructions_models(void)
{
	ui_car_model = create_ui_3d_object(get_ui_object(ui_instructions_screen, L"CAR_SCENE_AREA"));
	ui_spray_can_model = create_ui_3d_object(get_ui_object(ui_instructions_screen, L"SPRAY_CAN_SCENE_AREA"));
	ui_token_model = create_ui_3d_object(get_ui_object(ui_instructions_screen, L"TOKEN_SCENE_AREA"));
}

// FUNCTION: 0x4b6570
void update_instructions_models(void)
{
	if (get_gameflow_gameflow_type() == 2 && !get_player_race_running())
	{
		if (get_selected_challenge_car()->number_of_liveries <= 1)
			setup_instructions_models(0);
		else
			setup_instructions_models(1);
	}
	else
	{
		fn_set_ui_object_drawable[ui_car_model->obj->type](ui_car_model->obj, 0);
		fn_set_ui_object_drawable[ui_spray_can_model->obj->type](ui_spray_can_model->obj, 0);
		fn_set_ui_object_drawable[ui_token_model->obj->type](ui_token_model->obj, 0);
	}
}

// FUNCTION: 0x4b65e0
void turn_instructions_model(UI_3D_OBJECT *object)
{
	object->heading += 0.05f;
}

/* The car, its token, and a spray can when the car has another livery to win. */
// FUNCTION: 0x4b65f0
void setup_instructions_models(int show_spray_can)
{
	DATABASE_CAR *car;
	char *token_filename;

	fn_set_ui_object_drawable[ui_car_model->obj->type](ui_car_model->obj, 1);
	car = get_selected_challenge_car();
	token_filename = car->token_filename;
	if (show_spray_can)
	{
		set_ui_3d_object_path(ui_car_model, "3ddata\\cars\\");
		set_ui_3d_object_name(ui_car_model, car->body->object_3d_shape_name, 1, 0);
		set_ui_3d_object_draw_function(ui_car_model, turn_instructions_model);
		set_ui_3d_object_car(ui_car_model, car);
		ui_car_model->heading = 128.49864f;
		ui_car_model->camera_x = -0.3f;
		ui_car_model->camera_y = 0.34f;
		ui_car_model->camera_z = -12.240185f;
		ui_car_model->camera_heading = 1.0f;
		ui_car_model->camera_pitch = 7.799995f;
		fn_set_ui_object_drawable[ui_spray_can_model->obj->type](ui_spray_can_model->obj, 1);
		set_ui_3d_object_name(ui_spray_can_model, "paint_can", 0, 1);
		ui_spray_can_model->heading = 182.50194f;
		ui_spray_can_model->camera_x = 3.499997f;
		ui_spray_can_model->camera_y = 0.0f;
		ui_spray_can_model->camera_z = -9.910131f;
		ui_spray_can_model->camera_pitch = 9.4f;
		set_ui_3d_object_ambient_colour(ui_spray_can_model, 200, 200, 200, 255);
		set_ui_3d_object_light_colour(ui_spray_can_model, 200, 200, 200, 255);
		set_ui_3d_object_reflection(ui_spray_can_model, 0);
		fn_set_ui_object_drawable[ui_token_model->obj->type](ui_token_model->obj, 1);
		set_ui_3d_object_path(ui_token_model, "3ddata\\ui\\");
		set_ui_3d_object_name(ui_token_model, token_filename, 0, 0);
		ui_token_model->heading = 155.90031f;
		ui_token_model->roll = 180.0f;
		ui_token_model->camera_x = -9.700127f;
		ui_token_model->camera_y = 0.0f;
		ui_token_model->camera_z = -27.250528f;
		ui_token_model->camera_pitch = 6.099997f;
		set_ui_3d_object_ambient_colour(ui_token_model, 200, 200, 200, 255);
		set_ui_3d_object_light_colour(ui_token_model, 200, 200, 200, 255);
	}
	else
	{
		set_ui_3d_object_path(ui_car_model, "3ddata\\cars\\");
		set_ui_3d_object_name(ui_car_model, car->body->object_3d_shape_name, 1, 0);
		set_ui_3d_object_draw_function(ui_car_model, turn_instructions_model);
		set_ui_3d_object_car(ui_car_model, car);
		ui_car_model->heading = 128.49864f;
		ui_car_model->camera_x = 2.5f;
		ui_car_model->camera_y = 0.34f;
		ui_car_model->camera_z = -12.240185f;
		ui_car_model->camera_heading = 1.0f;
		ui_car_model->camera_pitch = 7.799995f;
		fn_set_ui_object_drawable[ui_token_model->obj->type](ui_token_model->obj, 1);
		set_ui_3d_object_path(ui_token_model, "3ddata\\ui\\");
		set_ui_3d_object_name(ui_token_model, token_filename, 0, 0);
		ui_token_model->heading = 155.90031f;
		ui_token_model->roll = 180.0f;
		ui_token_model->camera_x = -7.610079f;
		ui_token_model->camera_y = 0.0f;
		ui_token_model->camera_z = -27.250528f;
		ui_token_model->camera_pitch = 6.099997f;
		set_ui_3d_object_ambient_colour(ui_token_model, 200, 200, 200, 255);
		set_ui_3d_object_light_colour(ui_token_model, 200, 200, 200, 255);
	}
}
