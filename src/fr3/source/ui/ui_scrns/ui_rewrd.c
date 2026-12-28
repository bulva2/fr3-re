/* \fr3\source\ui\ui_scrns\ui_rewrd.c: shows what the player has just won (UI\REWRD.UI): up to two rewards, each a car, a track, a game
   mode, a competition, a cup, a token and so on. A pair of challenges is a choice between the two. File name from its error
   messages, the first function's name from FR2, the rest ours. Original range 0x4c0550-0x4c2861. */

#include <string.h>
#include <safestr.h>
#include <gamepool.h>
#include <debug.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <gametype.h>
#include "../../database/db_car.h"
#include <db_comp.h>
#include <parser.h>
#include <as_spch.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_3d.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_funcs.h>

#define MAX_RIBBON_TIME 0.5f
#define REWARD_GRAPHICS_MEMORY_POOL 0x46
#define NUM_REWARD_GRAPHICS 6

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

typedef struct REWARD_STRUCT REWARD;

extern int main_screen;
extern float frame_time;
extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_track_database(void);
extern LINKED_LIST *get_gameplay_database(void);
extern int all_asynchronous_file_loading_finished(void);
extern void update_asynchronous_file_system(int allow_new_file_load);
extern void get_reward(REWARD *reward, int *index, int *type);
extern void get_ribbon_graphic_filename(DATABASE_TRACK *track_data, char *filename, RGB_COLOUR *colour);
extern void draw_texture_graphic_virtual(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern OBJECT_3D_BOUNDS *get_object_3d_collision_bounds(object_3d_id_number id);
extern void *get_object_3d_shadow_bounds(object_3d_id_number id);
extern REWARD *get_gameflow_first_reward(void);											/* the first reward won, if any */
extern REWARD *get_gameflow_second_reward(void);											/* the second */
extern int get_number_of_challenges_won(int a);
extern char *get_reward_filename(int reward_type, int index);
extern void set_select_bar_position(UI_OBJECT *screen, UI_OBJECT *item, int position, int unused);

void rewards_notify_function(UI_OBJECT *obj, int arg);
void rewards_loaded_time_function(UI_OBJECT *obj, int arg);
void rewards_select_function(UI_OBJECT *obj, int arg);
void rewards_highlighted_function(UI_OBJECT *obj, int arg);
void leave_rewards_screen(void);
void reset_rewards_screen(void);
void show_rewards(void);
void show_reward(int number, int only_one, REWARD *reward);
void show_car_reward(int slot, int only_one, int index);
void show_track_reward(int slot, int only_one, int index);
void show_gameplay_reward(int slot, int only_one, int index);
void show_token_reward(int slot, int only_one, int index);
void show_competition_reward(int slot, int only_one, int index);
void show_challenge_reward(int slot, int only_one, int index);
void show_trophy_reward(int slot, int only_one, unsigned int index);
void show_cup_reward(int slot, int only_one, int index);
void show_paint_reward(int slot, int only_one, int index);
void show_challenge_theme_reward(int slot, int only_one, int index);
void reward_car_loaded_function(UI_3D_OBJECT *object);
void reward_token_loaded_function(UI_3D_OBJECT *object);
void reward_trophy_loaded_function(UI_3D_OBJECT *object);
void reward_3d_object_draw_function(UI_3D_OBJECT *object);
int load_track_reward_graphics(void);
void track_reward_draw_function(UI_OBJECT *obj, int arg);
void highlight_challenge_reward(void);
void challenge_reward_draw_function(UI_OBJECT *obj, int arg);
void competition_reward_draw_function(UI_OBJECT *obj, int arg);
void reward_title_start_time_function(UI_OBJECT *obj, int arg);
void reward_title_pulse_time_function(UI_OBJECT *obj, int arg);
void get_challenge_reward_graphics_filename(int number, char *filename);
void rewards_back_function(void);

UI_OBJECT *rewards_screen = 0;
UI_OBJECT *reward_title_bar = 0;
UI_OBJECT *reward_title_text = 0;
UI_OBJECT *reward_name = 0;
UI_OBJECT *reward_scene_area = 0;
UI_OBJECT *reward_graphic1 = 0;
UI_OBJECT *reward_graphic2 = 0;
UI_OBJECT *reward_graphic3 = 0;
UI_OBJECT *reward_graphic4 = 0;
UI_OBJECT *reward_graphic5 = 0;
UI_OBJECT *reward_graphic6 = 0;
UI_OBJECT *reward_challenge_description1 = 0;
UI_OBJECT *reward_challenge_description2 = 0;
UI_OBJECT *reward_challenge_button1 = 0;
UI_OBJECT *reward_challenge_button2 = 0;
UI_OBJECT *reward_select_bar = 0;
UI_3D_OBJECT *reward_3d_object = 0;
void *reward_ribbon_back = 0;
void *reward_ribbon = 0;
float reward_ribbon_time = 0.0f;
float reward_ribbon_x_size = 0.0f;
float reward_ribbon_y_size = 0.0f;
void *reward_graphics = 0;
void *reward_track_graphics = 0;
void *reward_data1 = 0;														/* a DATABASE_TRACK or DATABASE_CAR */
DATABASE_CAR *reward_data2 = 0;
int two_rewards = 0;
void (*reward_changed_function)(void) = 0;
int reward_graphic_loaded[NUM_REWARD_GRAPHICS] = {0, 0, 0, 0, 0, 0};
UI_OBJECT *reward_bottom_bar = 0;
int reward_title_pulses = 0;
REWARD *rewards[2];
int current_reward;
RGB_COLOUR track_ribbon_colour;

// FUNCTION: 0x4c0550
void initialise_ui_rewards_screens(void)
{
	rewards_screen = get_screen_ui_object(L"UI\\REWRD.UI");
	fn_set_ui_object_notify_on[rewards_screen->type](rewards_screen, 3);
	fn_set_ui_object_function[rewards_screen->type](rewards_screen, rewards_notify_function);
	reward_scene_area = get_ui_object(rewards_screen, L"SCENE_AREA_1");
	reward_3d_object = create_ui_3d_object(reward_scene_area);
	reward_title_bar = get_ui_object(rewards_screen, L"TITLE_BAR");
	reward_title_text = get_ui_object(rewards_screen, L"TITLE_TEXT");
	reward_name = get_ui_object(rewards_screen, L"REWARD_NAME");
	reward_graphic1 = get_ui_object(rewards_screen, L"GRAPHIC_1");
	reward_graphic2 = get_ui_object(rewards_screen, L"GRAPHIC_2");
	reward_graphic3 = get_ui_object(rewards_screen, L"GRAPHIC_3");
	reward_graphic4 = get_ui_object(rewards_screen, L"GRAPHIC_4");
	reward_graphic5 = get_ui_object(rewards_screen, L"GRAPHIC_5");
	reward_graphic6 = get_ui_object(rewards_screen, L"GRAPHIC_6");
	reward_challenge_description1 = get_ui_object(rewards_screen, L"CHALL_DESC_1");
	reward_challenge_description2 = get_ui_object(rewards_screen, L"CHALL_DESC_2");
	reward_challenge_button1 = get_ui_object(rewards_screen, L"CHALL_BUTTON_1");
	reward_challenge_button2 = get_ui_object(rewards_screen, L"CHALL_BUTTON_2");
	reward_select_bar = get_ui_object(rewards_screen, L"SELECT_BAR");
	set_ui_object_time_function(reward_title_bar, reward_title_start_time_function);
	fn_set_ui_object_highlighted_function[reward_select_bar->type](reward_select_bar, rewards_highlighted_function);
	fn_set_ui_object_function[reward_select_bar->type](reward_select_bar, rewards_select_function);
	reward_bottom_bar = get_ui_object(rewards_screen, L"VERTICAL_BOTTOM_BAR");
}

// FUNCTION: 0x4c0710
UI_OBJECT *get_ui_rewards_screen(void)
{
	return rewards_screen;
}

// FUNCTION: 0x4c0720
void rewards_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		initialise_race_screen(rewards_screen, 1, 0);
		reset_time_values(obj);
		current_reward = 0;
		reset_rewards_screen();
		set_ui_object_time_function(reward_select_bar, rewards_loaded_time_function);
		set_ui_selected_object(reward_select_bar);
		set_back_event_function_ptr(rewards_back_function);
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4c0780
void rewards_loaded_time_function(UI_OBJECT *obj, int arg)
{
	if (!all_asynchronous_file_loading_finished())
		return;
	set_ui_object_time_function(obj, 0);
	show_rewards();
}

// FUNCTION: 0x4c07a0
void rewards_select_function(UI_OBJECT *obj, int arg)
{
	int index;
	int type;

	if (get_ui_object_time_function(reward_select_bar))
		return;
	get_reward(rewards[current_reward], &index, &type);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x45, current_reward);
	set_game_flow_ui_module_state(2);
	leave_rewards_screen();
}

// FUNCTION: 0x4c0800
void rewards_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (arg && two_rewards == 1)
	{
		int direction = *(int *)arg;

		if (direction == 3 && rewards[1] && current_reward < 1)
			current_reward++;
		if (direction == 2 && current_reward > 0)
			current_reward--;
		if (reward_changed_function)
			reward_changed_function();
	}
}

// FUNCTION: 0x4c0870
void leave_rewards_screen(void)
{
	reset_rewards_screen();
}

// FUNCTION: 0x4c0880
void reset_rewards_screen(void)
{
	UI_OBJECT *graphics[NUM_REWARD_GRAPHICS];
	int i;

	fn_set_ui_object_virtual_y_start[reward_title_bar->type](reward_title_bar, 0.302083f);
	fn_set_ui_object_virtual_y_end[reward_title_bar->type](reward_title_bar, 0.302083f);
	fn_set_ui_object_text[reward_title_text->type](reward_title_text, L"");
	set_ui_object_time_function(reward_title_bar, reward_title_start_time_function);
	fn_set_ui_object_text[reward_name->type](reward_name, L"");
	fn_set_ui_object_drawable[reward_title_text->type](reward_title_text, 0);
	fn_set_ui_object_virtual_y_start[reward_title_text->type](reward_title_text, 0.302083f);
	fn_set_ui_object_virtual_y_end[reward_title_text->type](reward_title_text, 0.302083f);
	fn_set_ui_object_virtual_y_start[reward_name->type](reward_name, 0.358333f);
	fn_set_ui_object_virtual_y_end[reward_name->type](reward_name, 0.358333f);
	fn_set_ui_object_drawable[reward_name->type](reward_name, 1);
	fn_set_ui_object_text[reward_name->type](reward_name, L"");
	fn_set_ui_object_drawable[reward_challenge_button1->type](reward_challenge_button1, 0);
	fn_set_ui_object_drawable[reward_challenge_button2->type](reward_challenge_button2, 0);
	reset_ui_3d_object(reward_3d_object);
	set_ui_3d_object_loaded_function(reward_3d_object, 0);
	set_ui_3d_object_draw_function(reward_3d_object, 0);
	fn_set_ui_object_drawable[reward_scene_area->type](reward_scene_area, 0);
	graphics[0] = reward_graphic1;
	graphics[1] = reward_graphic2;
	graphics[2] = reward_graphic3;
	graphics[3] = reward_graphic4;
	graphics[4] = reward_graphic5;
	graphics[5] = reward_graphic6;
	for (i = 0; i < NUM_REWARD_GRAPHICS; i++)
	{
		if (reward_graphic_loaded[i] == 1)
		{
			void *graphic = fn_get_ui_object_texture_graphic[graphics[i]->type](graphics[i]);

			if (graphic)
				destroy_texture_graphic(graphic);
		}
	}
	for (i = 0; i < NUM_REWARD_GRAPHICS; i++)
		reward_graphic_loaded[i] = 0;
	fn_set_ui_object_texture_graphic[reward_graphic1->type](reward_graphic1, 0);
	fn_set_ui_object_texture_graphic[reward_graphic2->type](reward_graphic2, 0);
	fn_set_ui_object_texture_graphic[reward_graphic3->type](reward_graphic3, 0);
	fn_set_ui_object_texture_graphic[reward_graphic4->type](reward_graphic4, 0);
	fn_set_ui_object_texture_graphic[reward_graphic5->type](reward_graphic5, 0);
	fn_set_ui_object_texture_graphic[reward_graphic6->type](reward_graphic6, 0);
	if (reward_ribbon_back)
	{
		destroy_texture_graphic(reward_ribbon_back);
		reward_ribbon_back = 0;
	}
	if (reward_ribbon)
	{
		destroy_texture_graphic(reward_ribbon);
		reward_ribbon = 0;
	}
	if (reward_graphics)
	{
		destroy_texture_graphic_collection(reward_graphics);
		reward_graphics = 0;
	}
	if (reward_track_graphics)
	{
		destroy_texture_graphic_collection(reward_track_graphics);
		reward_track_graphics = 0;
	}
	fn_set_ui_object_draw_function[reward_graphic1->type](reward_graphic1, 0);
	fn_set_ui_object_draw_function[reward_graphic2->type](reward_graphic2, 0);
	fn_set_ui_object_draw_function[reward_graphic3->type](reward_graphic3, 0);
	fn_set_ui_object_draw_function[reward_graphic4->type](reward_graphic4, 0);
	fn_set_ui_object_draw_function[reward_graphic5->type](reward_graphic5, 0);
	fn_set_ui_object_draw_function[reward_graphic6->type](reward_graphic6, 0);
	fn_set_ui_object_colour_start[reward_graphic1->type](reward_graphic1, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_end[reward_graphic1->type](reward_graphic1, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_start[reward_graphic2->type](reward_graphic2, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_end[reward_graphic2->type](reward_graphic2, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_start[reward_graphic3->type](reward_graphic3, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_end[reward_graphic3->type](reward_graphic3, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_start[reward_graphic4->type](reward_graphic4, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_end[reward_graphic4->type](reward_graphic4, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_start[reward_graphic5->type](reward_graphic5, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_end[reward_graphic5->type](reward_graphic5, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_colour_start[reward_graphic5->type](reward_graphic5, 0xff, 0xff, 0xff, 0xff);				/* 5 again instead of 6, as in the original */
	fn_set_ui_object_colour_end[reward_graphic5->type](reward_graphic5, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_autosize[reward_graphic1->type](reward_graphic1, 0);
	fn_set_ui_object_autosize[reward_graphic2->type](reward_graphic2, 0);
	fn_set_ui_object_autosize[reward_graphic3->type](reward_graphic3, 0);
	fn_set_ui_object_autosize[reward_graphic4->type](reward_graphic4, 0);
	fn_set_ui_object_autosize[reward_graphic5->type](reward_graphic5, 0);
	fn_set_ui_object_autosize[reward_graphic6->type](reward_graphic6, 0);
	fn_set_ui_object_clear[reward_graphic1->type](reward_graphic1, 0);
	fn_set_ui_object_clear[reward_graphic2->type](reward_graphic2, 0);
	fn_set_ui_object_clear[reward_graphic3->type](reward_graphic3, 0);
	fn_set_ui_object_clear[reward_graphic4->type](reward_graphic4, 0);
	fn_set_ui_object_clear[reward_graphic5->type](reward_graphic5, 0);
	fn_set_ui_object_clear[reward_graphic6->type](reward_graphic6, 0);
	fn_set_ui_object_drawable[reward_graphic1->type](reward_graphic1, 0);
	fn_set_ui_object_drawable[reward_graphic2->type](reward_graphic2, 0);
	fn_set_ui_object_drawable[reward_graphic3->type](reward_graphic3, 0);
	fn_set_ui_object_drawable[reward_graphic4->type](reward_graphic4, 0);
	fn_set_ui_object_drawable[reward_graphic5->type](reward_graphic5, 0);
	fn_set_ui_object_drawable[reward_graphic6->type](reward_graphic6, 0);
	fn_set_ui_object_drawable[reward_challenge_description1->type](reward_challenge_description1, 0);
	fn_set_ui_object_drawable[reward_challenge_description2->type](reward_challenge_description2, 0);
	reward_data1 = 0;
	reward_data2 = 0;
	two_rewards = 0;
	reward_changed_function = 0;
	set_select_bar_position(rewards_screen, 0, 3, 0);
	fn_set_ui_object_drawable[reward_select_bar->type](reward_select_bar, 0);
	fn_set_ui_object_drawable[reward_bottom_bar->type](reward_bottom_bar, 1);
}

// FUNCTION: 0x4c0e40
void show_rewards(void)
{
	int index;
	volatile int type;

	rewards[0] = get_gameflow_first_reward();
	rewards[1] = get_gameflow_second_reward();
	current_reward = 0;
	if (rewards[0] && rewards[1])
	{
		show_reward(1, 0, rewards[0]);
		show_reward(2, 0, rewards[1]);
		two_rewards = 1;
	}
	else if (rewards[0])
	{
		show_reward(1, 1, rewards[0]);
		get_reward(rewards[0], &index, (int *)&type);
		play_application_speech_reward(type);
	}
	else
	{
		show_reward(1, 1, rewards[1]);
		get_reward(rewards[1], &index, (int *)&type);
		current_reward = 1;
		play_application_speech_reward(type);
	}
}

// FUNCTION: 0x4c0f50
void show_reward(int number, int only_one, REWARD *reward)
{
	int index;
	int type;

	get_reward(reward, &index, &type);
	number--;
	switch (type)
	{
		case 1:
			show_car_reward(number, only_one, index);
			break;
		case 2:
			show_challenge_reward(number, only_one, index);
			break;
		case 3:
			show_competition_reward(number, only_one, index);
			break;
		case 4:
			show_cup_reward(number, only_one, index);
			break;
		case 5:
			show_gameplay_reward(number, only_one, index);
			break;
		case 6:
			show_paint_reward(number, only_one, index);
			break;
		case 9:
			show_challenge_theme_reward(number, only_one, index);
			break;
		case 10:
			show_token_reward(number, only_one, index);
			break;
		case 11:
			show_track_reward(number, only_one, index);
			break;
		case 12:
			show_trophy_reward(number, only_one, index);
			break;
		default:
#line 784 "\fr3\source\ui\ui_scrns\ui_rewrd.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("REWRDS.C : Not a valid reward type");
	}
}

// FUNCTION: 0x4c1070
void show_car_reward(int slot, int only_one, int index)
{
	UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");
	DATABASE_CAR *car;
	DATABASE_BODY *body;

	fn_set_ui_object_text[title->type](title, get_text(0x4b7));
	car = (DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), index) + 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(car->text_enum));
	body = car->body;
	set_ui_3d_object_path(reward_3d_object, "3ddata\\cars\\");
	set_ui_3d_object_name(reward_3d_object, body->object_3d_shape_name, 1, 0);
	set_ui_3d_object_car(reward_3d_object, car);
	set_ui_3d_object_loaded_function(reward_3d_object, reward_car_loaded_function);
	set_ui_3d_object_draw_function(reward_3d_object, reward_3d_object_draw_function);
	fn_set_ui_object_drawable[reward_scene_area->type](reward_scene_area, 1);
}

// FUNCTION: 0x4c1140
void show_track_reward(int slot, int only_one, int index)
{
	float positions[2][2] = {{0.334375f, 0.414583f}, {0.548437f, 0.420833f}};
	float sizes[2][2] = {{0.1953125f, 0.262501f}, {0.11875f, 0.25625f}};
	UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");
	DATABASE_TRACK *track;

	fn_set_ui_object_text[title->type](title, get_text(0x4b8));
	track = (DATABASE_TRACK *)(get_linked_list_element_from_id(get_track_database(), index) + 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(track->text_enum));
	fn_set_ui_object_draw_function[reward_graphic1->type](reward_graphic1, track_reward_draw_function);
	reward_ribbon_time = 0.0f;
	reward_ribbon_back = 0;
	reward_ribbon = 0;
	update_asynchronous_file_system(0);
	reward_graphics = create_texture_graphic_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), "GRAPHICS\\GAME\\RIBBONS\\GRAPHICS", -1, 2);
	reward_track_graphics = create_texture_graphic_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), "GRAPHICS\\GAME\\TRACKS\\GRAPHICS", -1, 2);
	reward_data1 = track;
	fn_set_ui_object_virtual_x[reward_graphic1->type](reward_graphic1, positions[0][0]);
	fn_set_ui_object_virtual_y[reward_graphic1->type](reward_graphic1, positions[0][1]);
	fn_set_ui_object_virtual_x_size[reward_graphic1->type](reward_graphic1, sizes[0][0]);
	fn_set_ui_object_virtual_y_size[reward_graphic1->type](reward_graphic1, sizes[0][1]);
	fn_set_ui_object_virtual_x[reward_graphic2->type](reward_graphic2, positions[1][0]);
	fn_set_ui_object_virtual_y[reward_graphic2->type](reward_graphic2, positions[1][1]);
	fn_set_ui_object_virtual_x_size[reward_graphic2->type](reward_graphic2, sizes[1][0]);
	fn_set_ui_object_virtual_y_size[reward_graphic2->type](reward_graphic2, sizes[1][1]);
	fn_set_ui_object_drawable[reward_graphic1->type](reward_graphic1, 1);
	fn_set_ui_object_clear[reward_graphic1->type](reward_graphic1, 1);
}

// FUNCTION: 0x4c12f0
void show_gameplay_reward(int slot, int only_one, int index)
{
	float size[2] = {0.13125f, 0.175f};
	DATABASE_GAMEPLAY *gameplay_data;
	void *graphic;
	char filename[64];
	UI_OBJECT *title;
	RGB_COLOUR colour;

	colour.r = 0xff;
	colour.g = 0xf9;
	colour.b = 0x87;
	colour.a = 0xff;
	title = get_ui_object(rewards_screen, L"TITLE_TEXT");
	fn_set_ui_object_text[title->type](title, get_text(0x4b9));
	gameplay_data = (DATABASE_GAMEPLAY *)(get_linked_list_element_from_id(get_gameplay_database(), index) + 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(gameplay_data->ingame_text));
	safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\COMMON\\MODEICON\\%s.PSD", gameplay_data->icon_filename);
	graphic = get_texture_graphic_from_filename(filename);
	fn_set_ui_object_texture_graphic[reward_graphic1->type](reward_graphic1, graphic);
	reward_graphic_loaded[0] = 0;
	fn_set_ui_object_colour_start[reward_graphic1->type](reward_graphic1, colour.r, colour.g, colour.b, colour.a);
	fn_set_ui_object_colour_end[reward_graphic1->type](reward_graphic1, colour.r, colour.g, colour.b, colour.a);
	fn_set_ui_object_virtual_x_size[reward_graphic1->type](reward_graphic1, size[0]);
	fn_set_ui_object_virtual_y_size[reward_graphic1->type](reward_graphic1, size[1]);
	position_ui_object_centred_on_another_ui_object(reward_graphic1, rewards_screen);
	fn_set_ui_object_drawable[reward_graphic1->type](reward_graphic1, 1);
}

// FUNCTION: 0x4c1430
void show_token_reward(int slot, int only_one, int index)
{
	UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");
	DATABASE_CAR *car;

	fn_set_ui_object_text[title->type](title, get_text(0x4bc));
	car = (DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), index) + 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(car->token_text_enum));
	set_ui_3d_object_path(reward_3d_object, "3ddata\\ui\\");
	set_ui_3d_object_name(reward_3d_object, car->token_filename, 0, 0);
	set_ui_3d_object_loaded_function(reward_3d_object, reward_token_loaded_function);
	set_ui_3d_object_draw_function(reward_3d_object, reward_3d_object_draw_function);
	fn_set_ui_object_drawable[reward_scene_area->type](reward_scene_area, 1);
}

// FUNCTION: 0x4c14e0
void show_competition_reward(int slot, int only_one, int index)
{
	float size[2] = {0.095f, 0.175f};
	DATABASE_COMPETITION *competition;

	reward_title_text = get_ui_object(rewards_screen, L"TITLE_TEXT");
	fn_set_ui_object_text[reward_title_text->type](reward_title_text, get_text(0x4c0));
	competition = (DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(), index) + 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(competition->text));
	fn_set_ui_object_autosize[reward_graphic1->type](reward_graphic1, 1);
	reward_graphics = create_texture_graphic_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), "GRAPHICS\\GAME\\CMPICON\\GRAPHICS", -1, 2);
	fn_set_ui_object_draw_function[reward_graphic1->type](reward_graphic1, competition_reward_draw_function);
	fn_set_ui_object_item_number2[reward_graphic1->type](reward_graphic1, (int)competition->icon_filename);
	fn_set_ui_object_virtual_x_size[reward_graphic1->type](reward_graphic1, size[0]);
	fn_set_ui_object_virtual_y_size[reward_graphic1->type](reward_graphic1, size[1]);
	position_ui_object_centred_on_another_ui_object(reward_graphic1, rewards_screen);
	fn_set_ui_object_drawable[reward_graphic1->type](reward_graphic1, 1);
	fn_set_ui_object_clear[reward_graphic1->type](reward_graphic1, 1);
}

// FUNCTION: 0x4c1610
void show_challenge_reward(int slot, int only_one, int index)
{
	wchar_t name[64];
	float sizes[3][2] = {{0.140625f, 0.13333f}, {0.0703125f, 0.13333f}, {0.125f, 0.16666f}};
	DATABASE_CAR *car;
	char filename[128];
	float single_positions[3][2] = {{0.278125f, 0.427083f}, {0.589061f, 0.427083f}, {0.439063f, 0.416665f}};
	float (*graphic_positions)[2];
	float single_text_positions[2][2] = {{0.296875f, 0.3625f}, {0.267188f, 0.602081f}};
	float first_positions[3][2] = {{0.06875f, 0.470833f}, {0.359375f, 0.470833f}, {0.215625f, 0.460415f}};
	int row;
	UI_OBJECT *graphics[2][3];
	float first_text_positions[2][2] = {{0.1164305f, 0.377197f}, {0.104736f, 0.64375f}};
	float (*graphic_sizes)[2];
	float second_positions[3][2] = {{0.792184f, 0.470833f}, {0.568752f, 0.470833f}, {0.65625f, 0.460415f}};

	graphics[0][0] = reward_graphic1;
	graphics[0][1] = reward_graphic2;
	graphics[0][2] = reward_graphic3;
	graphics[1][0] = reward_graphic4;
	graphics[1][1] = reward_graphic5;
	graphics[1][2] = reward_graphic6;
	car = (DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), index) + 1);
	char_to_wchar(name, (unsigned char *)car->name);
	row = slot;
	if (row)
	{
		graphic_sizes = sizes;
		graphic_positions = second_positions;
		reward_data2 = car;
	}
	else
	{
		UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");

		if (only_one)
		{
			fn_set_ui_object_text[title->type](title, get_text(0x4be));
			graphic_sizes = sizes;
			fn_set_ui_object_virtual_x[reward_challenge_button1->type](reward_challenge_button1, single_text_positions[0][0]);
			fn_set_ui_object_virtual_y[reward_challenge_button1->type](reward_challenge_button1, single_text_positions[0][1]);
			fn_set_ui_object_virtual_x[reward_challenge_description1->type](reward_challenge_description1, single_text_positions[1][0]);
			fn_set_ui_object_virtual_y[reward_challenge_description1->type](reward_challenge_description1, single_text_positions[1][1]);
			fn_set_ui_object_virtual_x_size[reward_challenge_description1->type](reward_challenge_description1, 0.470313f);
			current_reward = 0;
			graphic_positions = single_positions;
		}
		else
		{
			fn_set_ui_object_text[title->type](title, get_text(0x4bf));
			graphic_sizes = sizes;
			graphic_positions = first_positions;
			fn_set_ui_object_virtual_x[reward_challenge_button1->type](reward_challenge_button1, first_text_positions[0][0]);
			fn_set_ui_object_virtual_y[reward_challenge_button1->type](reward_challenge_button1, first_text_positions[0][1]);
			fn_set_ui_object_virtual_x[reward_challenge_description1->type](reward_challenge_description1, first_text_positions[1][0]);
			fn_set_ui_object_virtual_y[reward_challenge_description1->type](reward_challenge_description1, first_text_positions[1][1]);
			fn_set_ui_object_virtual_x_size[reward_challenge_description1->type](reward_challenge_description1, 0.354688f);
			reward_changed_function = highlight_challenge_reward;
			current_reward = 0;
			highlight_challenge_reward();
			fn_set_ui_object_drawable[reward_select_bar->type](reward_select_bar, 1);
			fn_set_ui_object_drawable[reward_bottom_bar->type](reward_bottom_bar, 0);
		}
		update_asynchronous_file_system(0);
		get_challenge_reward_graphics_filename(get_number_of_challenges_won(1), filename);
		reward_graphics = create_texture_graphic_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), filename, -1, 2);
		reward_track_graphics = create_texture_graphic_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), "GRAPHICS\\GAME\\TRACKS\\GRAPHICS", -1, 2);
		fn_set_ui_object_draw_function[reward_graphic1->type](reward_graphic1, challenge_reward_draw_function);
		reward_data1 = car;
		fn_set_ui_object_drawable[reward_name->type](reward_name, 0);
	}
	fn_set_ui_object_virtual_x_size[graphics[row][0]->type](graphics[row][0], graphic_sizes[0][0]);
	fn_set_ui_object_virtual_y_size[graphics[row][0]->type](graphics[row][0], graphic_sizes[0][1]);
	fn_set_ui_object_virtual_x_size[graphics[row][1]->type](graphics[row][1], graphic_sizes[1][0]);
	fn_set_ui_object_virtual_y_size[graphics[row][1]->type](graphics[row][1], graphic_sizes[1][1]);
	fn_set_ui_object_virtual_x_size[graphics[row][2]->type](graphics[row][2], graphic_sizes[2][0]);
	fn_set_ui_object_virtual_y_size[graphics[row][2]->type](graphics[row][2], graphic_sizes[2][1]);
	fn_set_ui_object_virtual_x[graphics[row][0]->type](graphics[row][0], graphic_positions[0][0]);
	fn_set_ui_object_virtual_y[graphics[row][0]->type](graphics[row][0], graphic_positions[0][1]);
	fn_set_ui_object_virtual_x[graphics[row][1]->type](graphics[row][1], graphic_positions[1][0]);
	fn_set_ui_object_virtual_y[graphics[row][1]->type](graphics[row][1], graphic_positions[1][1]);
	fn_set_ui_object_virtual_x[graphics[row][2]->type](graphics[row][2], graphic_positions[2][0]);
	fn_set_ui_object_virtual_y[graphics[row][2]->type](graphics[row][2], graphic_positions[2][1]);
	fn_set_ui_object_colour[graphics[row][2]->type](graphics[row][2], 0xff, 0xf9, 0x87, 0xff);
	fn_set_ui_object_drawable[graphics[row][0]->type](graphics[row][0], 1);
	fn_set_ui_object_drawable[graphics[row][1]->type](graphics[row][1], 1);
	fn_set_ui_object_drawable[graphics[row][2]->type](graphics[row][2], 1);
	fn_set_ui_object_clear[graphics[row][0]->type](graphics[row][0], 1);
	fn_set_ui_object_clear[graphics[row][1]->type](graphics[row][1], 1);
	fn_set_ui_object_clear[graphics[row][2]->type](graphics[row][2], 1);
}

// FUNCTION: 0x4c1a40
void show_trophy_reward(int slot, int only_one, unsigned int index)
{
	UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");
	int text_enum;
	char *name;

	fn_set_ui_object_text[title->type](title, get_text(0x4c3));
	switch (index)
	{
		case 1:
			text_enum = 0x4fe;
			break;
		case 3:
			text_enum = 0x4ff;
			break;
		case 4:
			text_enum = 0x500;
			break;
		default:
			text_enum = 0x500;
#line 1477 "\fr3\source\ui\ui_scrns\ui_rewrd.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Not a valid trophy id (%d)", index);
			break;
	}
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(text_enum));
	name = get_reward_filename(12, index);
	set_ui_3d_object_path(reward_3d_object, "3ddata\\ui\\");
	set_ui_3d_object_name(reward_3d_object, name, 0, 0);
	set_ui_3d_object_loaded_function(reward_3d_object, reward_trophy_loaded_function);
	set_ui_3d_object_draw_function(reward_3d_object, reward_3d_object_draw_function);
	fn_set_ui_object_drawable[reward_scene_area->type](reward_scene_area, 1);
}

// FUNCTION: 0x4c1b50
void show_cup_reward(int slot, int only_one, int index)
{
	UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");
	DATABASE_COMPETITION *competition;

	fn_set_ui_object_text[title->type](title, get_text(0x573));
	competition = (DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(), index) + 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(competition->text));
	set_ui_3d_object_path(reward_3d_object, "3ddata\\ui\\");
	set_ui_3d_object_name(reward_3d_object, competition->cup_filename, 0, 0);
	set_ui_3d_object_loaded_function(reward_3d_object, reward_trophy_loaded_function);
	set_ui_3d_object_draw_function(reward_3d_object, reward_3d_object_draw_function);
	fn_set_ui_object_drawable[reward_scene_area->type](reward_scene_area, 1);
}

// FUNCTION: 0x4c1c00
void show_paint_reward(int slot, int only_one, int index)
{
	UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");
	DATABASE_CAR *car;

	fn_set_ui_object_text[title->type](title, get_text(0x4ba));
	fn_set_ui_object_drawable[reward_scene_area->type](reward_scene_area, 1);
	set_ui_3d_object_name(reward_3d_object, "paint_can", 0, 1);
	reward_3d_object->camera_z = -4.780015f;
	reward_3d_object->camera_heading = 0.4f;
	reward_3d_object->camera_pitch = 14.8f;
	set_ui_3d_object_ambient_colour(reward_3d_object, 200, 200, 200, 0xff);
	set_ui_3d_object_light_colour(reward_3d_object, 200, 200, 200, 0xff);
	set_ui_3d_object_centred(reward_3d_object, 0);
	set_ui_3d_object_draw_function(reward_3d_object, reward_3d_object_draw_function);
	reward_3d_object->heading = 160.7f;
	car = (DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), index) + 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(car->text_enum));
}

// FUNCTION: 0x4c1d00
void show_challenge_theme_reward(int slot, int only_one, int index)
{
	UI_OBJECT *title = get_ui_object(rewards_screen, L"TITLE_TEXT");

	fn_set_ui_object_text[title->type](title, get_text(0x4c5));
	fn_set_ui_object_drawable[reward_scene_area->type](reward_scene_area, 1);
	fn_set_ui_object_text[reward_name->type](reward_name, get_text(challenge_theme_info[index].challenge_theme_enum));
	set_ui_3d_object_path(reward_3d_object, "3ddata\\ui\\");
	set_ui_3d_object_name(reward_3d_object, get_reward_filename(9, index), 0, 0);
	set_ui_3d_object_loaded_function(reward_3d_object, reward_trophy_loaded_function);
	set_ui_3d_object_draw_function(reward_3d_object, reward_3d_object_draw_function);
}

// FUNCTION: 0x4c1dd0
void reward_car_loaded_function(UI_3D_OBJECT *object)
{
	get_object_3d_shadow_bounds(get_object_3d_id_from_name(object->database_id.number, object->name));
	object->camera_z = -7.3f;
	object->camera_y = 1.9f;
	object->camera_pitch = -4.5f;
	object->heading = 151.6f;
}

// FUNCTION: 0x4c1e10
void reward_token_loaded_function(UI_3D_OBJECT *object)
{
	object->camera_z = -12.17f;
	object->camera_y = 0.437f;
	object->camera_pitch = 3.6f;
	object->roll = 180.0f;
	set_ui_3d_object_ambient_colour(object, 170, 170, 170, 0xff);
	set_ui_3d_object_light_colour(object, 170, 170, 170, 0xff);
	set_ui_3d_object_light_pitch(object, 30.0f);
	object->heading = 40.5f;
}

// FUNCTION: 0x4c1e80
void reward_trophy_loaded_function(UI_3D_OBJECT *object)
{
	float distance;
	float y_size;
	float x_size;
	float z_size;
	OBJECT_3D_BOUNDS *bounds;
	float x_distance;
	float z_distance;
	float y_distance;

	set_ui_3d_object_ambient_colour(object, 170, 170, 170, 0xff);
	set_ui_3d_object_light_colour(object, 170, 170, 170, 0xff);
	set_ui_3d_object_light_pitch(object, 30.0f);
	object->heading = 138.09924f;
	object->camera_z = -8.75f;
	object->camera_pitch = 15.2f;
	bounds = get_object_3d_collision_bounds(get_object_3d_id_from_name(object->database_id.number, object->name));
	x_size = bounds->xmax - bounds->xmin;
	y_size = bounds->ymax - bounds->ymin;
	z_size = bounds->zmax - bounds->zmin;
	x_distance = x_size * 2.185387f;
	object->roll = 0.0f;
	z_distance = z_size * 2.185387f;
	distance = MAX(x_distance, z_distance);
	y_distance = y_size * 3.243629f;
	distance = MAX(distance, y_distance);
	object->heading = 133.0f;
	object->camera_z = -distance;
}

// FUNCTION: 0x4c1f70
void reward_3d_object_draw_function(UI_3D_OBJECT *object)
{
	object->heading += frame_time * 10.0f;
}

// FUNCTION: 0x4c1f90
int load_track_reward_graphics(void)
{
	char filename[128];
	char name[64];

	if (((int *)reward_graphics)[3] == 4 && ((int *)reward_track_graphics)[3] == 4)
	{
		if (!reward_ribbon_back && !reward_ribbon && !fn_get_ui_object_texture_graphic[reward_graphic2->type](reward_graphic2))
		{
			void *graphic;
			DATABASE_TRACK *track = reward_data1;

			reward_ribbon_back = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_graphics, "RIBBAK");
			get_ribbon_graphic_filename(track, filename, &track_ribbon_colour);
			safe_sprintf(name, sizeof(name), "%s", strrchr(filename, '\\') + 1);
			name[strlen(name) - 4] = 0;
			reward_ribbon = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_graphics, name);
			graphic = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_track_graphics, track->icon_filename);
			fn_set_ui_object_texture_graphic[reward_graphic2->type](reward_graphic2, graphic);
			reward_graphic_loaded[1] = 1;
			fn_set_ui_object_drawable[reward_graphic2->type](reward_graphic2, 1);
		}
		return 1;
	}
	return 0;
}

// FUNCTION: 0x4c20e0
void track_reward_draw_function(UI_OBJECT *obj, int arg)
{
	float x_border;
	float y_border;
	float x_size;
	float y_size;
	float x;
	float y;

	if (load_track_reward_graphics() != 1)
		return;
	x_border = 8.0f / get_screen_width(main_screen);
	y_border = 8.0f / get_screen_height(main_screen);
	reward_ribbon_x_size = fn_get_ui_object_virtual_x_size[obj->type](obj) - x_border;
	reward_ribbon_y_size = fn_get_ui_object_virtual_y_size[obj->type](obj) - y_border;
	x = fn_get_ui_object_virtual_x[obj->type](obj);
	y = fn_get_ui_object_virtual_y[obj->type](obj);
	x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	x = fn_get_ui_object_virtual_x[obj->type](obj);
	y = fn_get_ui_object_virtual_y[obj->type](obj);
	draw_texture_graphic_virtual(x, y, x + x_size, y + y_size, reward_ribbon, track_ribbon_colour);
	reward_ribbon_time += frame_time;
	reward_ribbon_time = CLAMP(reward_ribbon_time, 0.0f, MAX_RIBBON_TIME);
}

// FUNCTION: 0x4c2250
void highlight_challenge_reward(void)
{
	set_ui_object_t_value_increment_type(get_ui_object(rewards_screen, L"BAR_PULSE"), 2);
	if (current_reward == 0)
		set_select_bar_position(rewards_screen, reward_challenge_button1, 1, 0);
	else
		set_select_bar_position(rewards_screen, reward_challenge_button2, 2, 0);
}

// FUNCTION: 0x4c22b0
void challenge_reward_draw_function(UI_OBJECT *obj, int arg)
{
	DATABASE_CAR *car1;
	DATABASE_CAR *car2;
	CHALLENGE_INFO *info;
	DATABASE_TRACK *track;
	DATABASE_GAMEPLAY *gameplay_data;
	void *graphic;
	char filename[64];
	wchar_t text[256];

	if (((int *)reward_graphics)[3] != 4 || ((int *)reward_track_graphics)[3] != 4)
		return;
	car1 = reward_data1;
	car2 = reward_data2;
	info = get_challenge_info_array_ptr(car1->car_id);
	graphic = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_graphics, car1->liveries[0].name);
	fn_set_ui_object_texture_graphic[reward_graphic1->type](reward_graphic1, graphic);
	reward_graphic_loaded[0] = 1;
	track = info->track_data;
	graphic = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_track_graphics, track->icon_filename);
	fn_set_ui_object_texture_graphic[reward_graphic2->type](reward_graphic2, graphic);
	reward_graphic_loaded[1] = 1;
	gameplay_data = info->gameplay_data;
	safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\COMMON\\MODEICON\\%s.PSD", gameplay_data->icon_filename);
	graphic = get_texture_graphic_from_filename(filename);
	fn_set_ui_object_texture_graphic[reward_graphic3->type](reward_graphic3, graphic);
	reward_graphic_loaded[2] = 0;
	fn_set_ui_object_drawable[reward_challenge_description1->type](reward_challenge_description1, 1);
	safe_swprintf(text, 256, L"%s : %s\n%s : %s", get_text(0x1d5), get_text(track->text_enum), get_text(0xc6), get_text(gameplay_data->ingame_text));
	fn_set_ui_object_text[reward_challenge_description1->type](reward_challenge_description1, text);
	fn_set_ui_object_text[reward_challenge_button1->type](reward_challenge_button1, get_text(car1->short_text_enum));
	fn_set_ui_object_drawable[reward_challenge_button1->type](reward_challenge_button1, 1);
	if (car2)
	{
		info = get_challenge_info_array_ptr(car2->car_id);
		graphic = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_graphics, car2->liveries[0].name);
		fn_set_ui_object_texture_graphic[reward_graphic4->type](reward_graphic4, graphic);
		reward_graphic_loaded[3] = 1;
		track = info->track_data;
		graphic = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_track_graphics, track->icon_filename);
		fn_set_ui_object_texture_graphic[reward_graphic5->type](reward_graphic5, graphic);
		reward_graphic_loaded[4] = 1;
		gameplay_data = info->gameplay_data;
		safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\COMMON\\MODEICON\\%s.PSD", gameplay_data->icon_filename);
		graphic = get_texture_graphic_from_filename(filename);
		fn_set_ui_object_texture_graphic[reward_graphic6->type](reward_graphic6, graphic);
		reward_graphic_loaded[5] = 0;
		fn_set_ui_object_drawable[reward_challenge_description2->type](reward_challenge_description2, 1);
		safe_swprintf(text, 256, L"%s : %s\n%s : %s", get_text(0x1d5), get_text(track->text_enum), get_text(0xc6), get_text(gameplay_data->ingame_text));
		fn_set_ui_object_text[reward_challenge_description2->type](reward_challenge_description2, text);
		fn_set_ui_object_text[reward_challenge_button2->type](reward_challenge_button2, get_text(car2->short_text_enum));
		fn_set_ui_object_drawable[reward_challenge_button2->type](reward_challenge_button2, 1);
	}
	fn_set_ui_object_clear[reward_graphic1->type](reward_graphic1, 0);
	fn_set_ui_object_clear[reward_graphic2->type](reward_graphic2, 0);
	fn_set_ui_object_clear[reward_graphic3->type](reward_graphic3, 0);
	fn_set_ui_object_clear[reward_graphic4->type](reward_graphic4, 0);
	fn_set_ui_object_clear[reward_graphic5->type](reward_graphic5, 0);
	fn_set_ui_object_clear[reward_graphic6->type](reward_graphic6, 0);
	fn_set_ui_object_draw_function[reward_graphic1->type](reward_graphic1, 0);
}

// FUNCTION: 0x4c2640
void competition_reward_draw_function(UI_OBJECT *obj, int arg)
{
	char *filename;
	void *graphic;

	if (((int *)reward_graphics)[3] != 4)
		return;
	fn_set_ui_object_draw_function[obj->type](obj, 0);
	filename = (char *)fn_get_ui_object_item_number2[reward_graphic1->type](reward_graphic1);
	fn_set_ui_object_item_number2[reward_graphic1->type](reward_graphic1, 0);
	graphic = create_texture_graphic_from_collection(get_game_memory_pool(REWARD_GRAPHICS_MEMORY_POOL), reward_graphics, filename);
	fn_set_ui_object_texture_graphic[reward_graphic1->type](reward_graphic1, graphic);
	fn_set_ui_object_clear[reward_graphic1->type](reward_graphic1, 0);
	reward_graphic_loaded[0] = 1;
	fn_set_ui_object_colour[reward_graphic1->type](reward_graphic1, 0xff, 0xf9, 0x87, 0xff);
}

// FUNCTION: 0x4c26f0
void reward_title_start_time_function(UI_OBJECT *obj, int arg)
{
	fn_set_ui_object_drawable[reward_title_text->type](reward_title_text, 1);
	fn_set_ui_object_font_colour_start[reward_title_text->type](reward_title_text, 0xff, 0xf9, 0x87, 0xff);
	fn_set_ui_object_font_colour_end[reward_title_text->type](reward_title_text, ui_red_text_colour.r, ui_red_text_colour.g, ui_red_text_colour.b, ui_red_text_colour.a);
	fn_set_ui_object_colour_t_value_increment_type[reward_title_text->type](reward_title_text, 2);
	reset_colour_time_values(reward_title_text);
	set_ui_object_time_function(reward_title_text, reward_title_pulse_time_function);
	set_ui_object_time_function(reward_title_bar, 0);
}

// FUNCTION: 0x4c27a0
void reward_title_pulse_time_function(UI_OBJECT *obj, int arg)
{
	reward_title_pulses++;
	if (reward_title_pulses < 2)
	{
		fn_set_ui_object_font_colour_end[reward_title_text->type](reward_title_text, 0xff, 0xf9, 0x87, 0xff);
		fn_set_ui_object_font_colour_start[reward_title_text->type](reward_title_text, ui_red_text_colour.r, ui_red_text_colour.g, ui_red_text_colour.b, ui_red_text_colour.a);
	}
	else
	{
		reward_title_pulses = 0;
		fn_set_ui_object_font_colour[reward_title_text->type](reward_title_text, 0xce, 0xce, 0xce, 0xff);
		set_ui_object_time_function(reward_title_text, 0);
	}
}

// FUNCTION: 0x4c2840
void get_challenge_reward_graphics_filename(int number, char *filename)
{
	safe_sprintf(filename, 128, "GRAPHICS\\GAME\\CHALL\\RWD%d\\GRAPHICS", number);
}

// FUNCTION: 0x4c2860
void rewards_back_function(void)
{
}
