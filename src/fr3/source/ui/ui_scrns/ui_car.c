/* \fr3\source\ui\ui_scrns\ui_car.c: the car select screen (UI\CAR.UI): first a car group is chosen, then one of its cars, for one or two
   players. The highlighted car's model is loaded in the background and turns round in a window. File name from its error
   messages; names are ours. Original range 0x4a9690-0x4abf3f. */

#include <math.h>
#include <string.h>
#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <gametype.h>
#include <gamepool.h>
#include <db_game.h>
#include "../../database/db_car.h"
#include <control.h>
#include <dinput.h>
#include <ev_push.h>
#include <obj3d.h>
#include <app3d.h>
#include <matrix.h>
#include <3denvset.h>
#include <colour.h>
#include <as_spch.h>
#include <snd_init.h>
#include <translat.h>
#include <frametime.h>
#include <network.h>
#include <ui_object.h>
#include <ui_attrs.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>

#define PI 3.14159265359
#define RAD(angle) ((angle) * (float)(PI / 180.0))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define NUM_CAR_GROUPS 6
#define NUM_CAR_ROWS 2
#define NUM_CAR_COLUMNS 8
#define NUM_WHEELS 4
#define NUM_EXHAUSTS 4
#define GAME_POOL_UI_3D_DATABASE 6
#define GAME_POOL_UI_3D 0x46
#define REWARD_TYPE_CAR 1
#define REWARD_TYPE_CAR_LIVERY 6
#define UI_DATA_PLAYER_ONE_CAR 2
#define UI_DATA_PLAYER_TWO_CAR 3
#define CAR_ZOOM_SPEED 55.500023f

/* A part of an object; known members only. */
typedef struct
{
	int unknown_0;
	int unknown_4;
	unsigned int visible : 1;
	unsigned int unknown_8_1 : 31;
	int unknown_c[8];
	float unknown_2c;
} OBJECT_3D_SUB_INSTANCE;

typedef struct
{
	INSTANCE_3D *search_object;
	OBJECT_3D_SUB_INSTANCE *result_sub_object;
	int search_depth;
	object_3d_id_number sub_object_id;
	void *object_scene;
	float relative_heading_initial;
	float relative_pitch_initial;
	float relative_roll_initial;
} OBJECT_3D_SUB_OBJECT_SEARCH_DATA;

typedef enum
{
	SUB_OBJECT_SEARCH_RESULT_INVALID,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_PRESENT
} SUB_OBJECT_SEARCH_RESULT_TYPES;

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

typedef struct EVENT_STACK_STRUCT
{
	void (*function)(void);
	char *name;
} EVENT_STACK;

extern ENV_3D *main_3d_env;
extern EVENT_STACK *get_event_stack_head(void);
extern LINKED_LIST *get_car_database(void);
extern float get_car_database_car_performance(DATABASE_CAR *car_data, int type);
extern DATABASE_CAR *get_competition_player_car(void);
extern int get_reward_unlocked(int type, int index);
extern int get_gameflow_current_ui_module_type(void);
extern void *get_car_selected_livery_graphic(DATABASE_CAR *car, int livery);
extern void *get_key_c_graphic(void);
extern void ui_player_two_events(void);
extern NETWORK_SESSION *get_network_race_session(void);
extern int get_network_session_criteria(NETWORK_SESSION *session, int index);
extern void get_gameflow_next_race_setup(void);
extern int get_gameflow_gameflow_type(void);
extern int get_last_ui_module_move_type(void);
extern void set_gameflow_selected_player_livery(int player, int livery);
extern LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void);								/* selected game type */
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player);						/* selected car */
extern void set_driver_profile_selected_car_livery(int player, int car_id, int livery);
extern int get_driver_profile_selected_car_livery(int player, int car_id);
extern int get_valid_car_livery_index_from_car_livery_type(DATABASE_CAR *car, int livery_type);
extern void initialise_screen(UI_OBJECT *obj, int text, int a, int b);
extern void initialise_menubar(UI_OBJECT *obj);
extern void change_draw_order_to_draw_last(UI_OBJECT *obj);
extern void initialise_help_bar_system(UI_OBJECT *obj, int text);
extern void start_screen_select_animation(UI_OBJECT *screen);
extern void consume_events(void);
extern void set_screen_animation_callback(void (*function)(void));
extern object_3d_id_number start_object_3d_database_load(MEMORY_POOL pool, char *filename);	/* start loading a database in the background */
extern int get_object_3d_database_loaded(object_3d_id_number id);								/* has it been loaded? */
extern object_3d_id_number get_object_3d_sub_object_id_from_name(object_3d_id_number id, char *name);
extern OBJECT_3D_BOUNDS *get_object_3d_collision_bounds(object_3d_id_number id);
extern void set_object_3d_texture_cache_information(MEMORY_POOL pool, INSTANCE_3D *instance);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);
extern object_3d_id_number get_object_3d_livery_id_from_name(object_3d_id_number id, char *name);
extern int get_object_3d_scene_references_livery_id(object_3d_id_number id, object_3d_id_number livery_id);
extern void set_object_3d_livery_id(INSTANCE_3D *instance, object_3d_id_number livery_id);
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object_from_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *parent_search,
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern INSTANCE_3D *construct_game_3d_object(int pool, object_3d_id_number id);
extern void destruct_game_3d_object(int pool, INSTANCE_3D *instance);
extern void problem_log_printf(const char *format, ...);
extern void end_2d_rendering(void);
extern int begin_2d_rendering(void);
extern void draw_application_3d_object_instance(INSTANCE_3D *instance);

extern UI_OBJECT *car_weight_bar;
extern UI_OBJECT *car_topspeed_bar;
extern UI_OBJECT *glow;
extern UI_OBJECT *carname_menu_bar;
extern UI_OBJECT *group_menu_bar;
extern UI_OBJECT *agility_rating_bar;
extern UI_OBJECT *car_colour_icon;
extern UI_OBJECT *car_info_window;
extern UI_OBJECT *car_acceleration_bar;
extern UI_OBJECT *group_window;
extern UI_OBJECT *carname_object;

void car_notify_function(UI_OBJECT *obj, int arg);
void show_car_groups(void);
void leave_car_groups(void);
void car_group_highlighted_function(UI_OBJECT *obj, int arg);
void car_group_select_function(UI_OBJECT *obj, int arg);
void update_car_icon_graphics(void);
void start_car_selection(void);
void car_matrix_time_function(UI_OBJECT *obj, int arg);
void show_cars(void);
void finish_car_selection(void);
void car_outro_finished(void);
void car_icon_outro_time_function(UI_OBJECT *obj, int arg);
void car_highlighted_function(UI_OBJECT *obj, int arg);
void car_select_function(UI_OBJECT *obj, int arg);
void car_select_events(void);
void car_back_event(EVENT *event);
void car_livery_event(EVENT *event);
void rating_bar_time_function(UI_OBJECT *obj, int arg);
void car_glow_notify_function(UI_OBJECT *obj, int arg);
void car_model_draw_function(UI_OBJECT *obj, int arg);
void create_ui_car_model(void);
void set_car_model_parts(object_3d_id_number id);
void set_car_model_part_visible(INSTANCE_3D *instance, object_3d_id_number id, int visible);
void destroy_ui_car_model(void);
void set_car_model_livery(INSTANCE_3D *instance, DATABASE_BODY *body, int livery);
int get_car_unlocked(int id);
int get_car_group_available(int car_group, int game_type);

UI_OBJECT *car_screen = 0;
unsigned char car_outro_finished_flag = 0;
unsigned char car_icon_outro_finished_flag = 0;
unsigned char car_screen_busy = 0;
int selected_car_livery = 0;
int car_player_index = -1;
int selected_car_group = 0;
float car_weight_rating = 0.0f;
float car_agility_rating = 0.0f;
float car_top_speed_rating = 0.0f;
float car_acceleration_rating = 0.0f;
unsigned char car_database_loading = 0;
unsigned char car_database_loaded = 0;
unsigned char car_locked_colour = 0xff;
INSTANCE_3D *car_model = 0;
INSTANCE_3D *car_shadow_model = 0;
object_3d_id_number car_database_id = INVALID_OBJECT_3D_ID;
DATABASE_CAR *car_model_data = 0;
int car_ui_module_type = 0;
float car_model_x = 10.0f;
float car_model_target_x = 0.75f;
float car_model_y = 0.0f;
float car_model_z = 0.0f;
float car_model_heading = 0.0f;
LINKED_LIST_ELEMENT *highlighted_car = 0;
int car_unlocked = 0;

int car_groups_unlocked[NUM_CAR_GROUPS];
UI_OBJECT *car_group_button[NUM_CAR_GROUPS];
UI_OBJECT *car_icon[NUM_CAR_ROWS][NUM_CAR_COLUMNS];
LINKED_LIST_ELEMENT *selected_car_element;
int model_t_id;
UI_OBJECT *car_wrong_car;
UI_OBJECT *livery_text;
UI_OBJECT *carname_window;
UI_OBJECT *car_locked_text;
UI_OBJECT *car_matrixwindow;
UI_OBJECT *car_info_title;
UI_OBJECT *car_weight_bar;
UI_OBJECT *car_topspeed_bar;
UI_OBJECT *glow;
UI_OBJECT *carname_menu_bar;
UI_OBJECT *group_menu_bar;
UI_OBJECT *agility_rating_bar;
UI_OBJECT *car_colour_icon;
UI_OBJECT *car_info_window;
UI_OBJECT *car_acceleration_bar;
UI_OBJECT *group_window;
UI_OBJECT *carname_object;

// FUNCTION: 0x4a9690
void initialise_ui_car_screens(void)
{
	int i;
	int row;
	int column;
	float y;
	float x;
	float x_size;

	selected_car_group = 0;
	car_player_index = 0;
	car_screen = get_screen_ui_object(L"UI\\CAR.UI");
	fn_set_ui_object_notify_on[car_screen->type](car_screen, 3);
	fn_set_ui_object_function[car_screen->type](car_screen, car_notify_function);
	car_matrixwindow = get_ui_object(car_screen, L"MATRIXWINDOW");
	fn_set_ui_object_draw_function[car_matrixwindow->type](car_matrixwindow, car_model_draw_function);
	group_window = get_ui_object(car_screen, L"GROUPWINDOW");
	group_menu_bar = get_ui_object(group_window, L"MENUBAR");
	carname_window = get_ui_object(car_screen, L"CARNAMEWINDOW");
	car_info_window = get_ui_object(car_screen, L"CARINFOWINDOW");
	car_info_title = get_ui_object(car_info_window, L"TITLE");
	carname_menu_bar = get_ui_object(carname_window, L"MENUBAR");
	car_colour_icon = get_ui_object(car_screen, L"COLOUR_ICON");
	livery_text = get_ui_object(car_screen, L"COLOUR_TEXT");
	car_locked_text = get_ui_object(car_screen, L"LOCKEDTEXT");
	carname_object = get_ui_object(car_screen, L"CARNAME");
	car_topspeed_bar = get_ui_object(car_screen, L"TOPSPEED");
	agility_rating_bar = get_ui_object(car_screen, L"AGILITY");
	car_acceleration_bar = get_ui_object(car_screen, L"ACCELERATION");
	car_weight_bar = get_ui_object(car_screen, L"WEIGHT");
	car_wrong_car = get_ui_object(car_screen, L"WRONGCAR");
	for (i = 0; i < NUM_CAR_GROUPS; i++)
		car_group_button[i] = 0;
	glow = create_ui_object(UI_TYPE_BUTTON,
		ui_attr_parent, car_matrixwindow,
		ui_attr_object_id, L"GLOWBUTTON",
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_size_start, 0.103125, 0.102083,
		ui_attr_size_end, 0.119125, 0.122083,
		ui_attr_colour_start, 0xff, 0xff, 0, 0,
		ui_attr_colour_end, 0xff, 0xff, 0, 0xff,
		ui_attr_time_length, 0.166667,
		ui_attr_stretch_graphic, 1,
		ui_attr_texture_graphic_enum, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\CARGLOW.PSD"),
		ui_attr_end);
	fn_set_ui_object_function[glow->type](glow, car_glow_notify_function);
	y = 0.62f;
	for (row = 0; row < NUM_CAR_ROWS; row++)
	{
		float y_size;

		x = 0.064131f;
		for (column = 0; column < NUM_CAR_COLUMNS; column++)
		{
			car_icon[row][column] = create_ui_object(UI_TYPE_BUTTON,
				ui_attr_parent, car_matrixwindow,
				ui_attr_item_number, row * NUM_CAR_COLUMNS + column,
				ui_attr_virtual_position_start, x, y - 0.5f,
				ui_attr_virtual_position_end, x, y,
				ui_attr_virtual_size, 0.103125, 0.102083,
				ui_attr_function, car_select_function,
				ui_attr_highlighted_function, car_highlighted_function,
				ui_attr_highlighted_position_start, x, y,
				ui_attr_highlighted_position_end, x - 0.004f, y - 0.005f,
				ui_attr_highlighted_size_start, 0.103125, 0.102083,
				ui_attr_highlighted_size_end, 0.111125, 0.112083,
				ui_attr_stretch_graphic, 1,
				ui_attr_offset_time, column * 0.033333,
				ui_attr_time_length, 0.133333,
				ui_attr_end);
			x_size = (float)floor(fn_get_ui_object_x_size[car_icon[row][column]->type](car_icon[row][column])) + 5.0f;
			if (row) { }	/* a check without its error message, splits the block here */
			x_size /= get_screen_width(main_screen);
			x += x_size;
			if (column >= 1)
			{
				fn_set_ui_object_right_connection[car_icon[row][column - 1]->type](car_icon[row][column - 1], car_icon[row][column]);
				fn_set_ui_object_left_connection[car_icon[row][column]->type](car_icon[row][column], car_icon[row][column - 1]);
			}
		}
		fn_set_ui_object_right_connection[car_icon[row][column - 1]->type](car_icon[row][column - 1], car_icon[row][0]);
		fn_set_ui_object_left_connection[car_icon[row][0]->type](car_icon[row][0], car_icon[row][column - 1]);
		if (row >= 1)
		{
			for (column = 0; column < NUM_CAR_COLUMNS; column++)
			{
				fn_set_ui_object_down_connection[car_icon[row - 1][column]->type](car_icon[row - 1][column], car_icon[row][column]);
				fn_set_ui_object_up_connection[car_icon[row][column]->type](car_icon[row][column], car_icon[row - 1][column]);
			}
		}
		y_size = (float)floor(fn_get_ui_object_y_size[car_icon[row][0]->type](car_icon[row][0])) + 5.0f;
		y_size /= get_screen_height(main_screen);
		y += y_size;
	}
	for (column = 0; column < NUM_CAR_COLUMNS; column++)
	{
		fn_set_ui_object_down_connection[car_icon[row - 1][column]->type](car_icon[row - 1][column], car_icon[0][column]);
		fn_set_ui_object_up_connection[car_icon[0][column]->type](car_icon[0][column], car_icon[row - 1][column]);
	}
	fn_set_ui_object_texture_graphic[car_colour_icon->type](car_colour_icon, get_key_c_graphic());
	model_t_id = get_database_car_data("MODEL_T")->car_id;
}

// FUNCTION: 0x4a9bf0
void car_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		wchar_t name[32];
		char found[NUM_CAR_GROUPS];
		LINKED_LIST_ELEMENT *element;
		int number;
		int car_group;
		int row;

		get_gameflow_next_race_setup();
		car_player_index = 0;
		car_group = 0;
		number = 1;
		car_ui_module_type = get_gameflow_current_ui_module_type();
		car_screen_busy = 0;
		selected_car_group = 1;
		element = get_gameflow_current_car_element(0);
		if (element)
			selected_car_group = ((DATABASE_CAR *)(element + 1))->car_group_type;
		else
			selected_car_group = 1;
		memset(found, 0, sizeof(found));
		for (element = get_car_database()->first_element; element; element = element->next)
		{
			DATABASE_CAR *car = (DATABASE_CAR *)(element + 1);

			if (car->approved)
			{
				car_group = car->car_group_type;
				if (!found[car_group])
				{
					UI_OBJECT *button;
					LINKED_LIST_ELEMENT *game;

					found[car_group] = 1;
					safe_swprintf(name, 32, L"BUTTON%d", number);
					button = get_ui_object(car_screen, name);
					car_group_button[car_group] = button;
					fn_set_ui_object_drawable[button->type](button, 1);
					fn_set_ui_object_item_number[button->type](button, car_group);
					fn_set_ui_object_function[button->type](button, car_group_select_function);
					fn_set_ui_object_highlighted_function[button->type](button, car_group_highlighted_function);
					fn_set_ui_object_text_enum[button->type](button, car_group_info[car_group].car_group_enum);
					fn_set_ui_object_disabled[button->type](button, 0);
					game = get_gameflow_current_mode_element();
					if (game)
						car_groups_unlocked[car_group] = get_car_group_available(car_group, ((DATABASE_GAMEPLAY *)(game + 1))->game_type);
					else
						car_groups_unlocked[car_group] = 1;
					number++;
				}
			}
		}
		for (row = 0; row < NUM_CAR_GROUPS; row++)
		{
			if (!found[car_group])	/* not found[row] */
				fn_set_ui_object_drawable[car_group_button[row]->type](car_group_button[row], 0);
		}
		for (row = 0; row < NUM_CAR_ROWS; row++)
		{
			int column;

			for (column = 0; column < NUM_CAR_COLUMNS; column++)
				fn_set_ui_object_position_t_value_increment_type[car_icon[row][column]->type](car_icon[row][column], 0);
		}
		if (get_last_ui_module_move_type() == 1)
			start_car_selection();
		else if (car_ui_module_type == UI_MODULE_COMPETITION_CAR_SELECT)
		{
			selected_car_group = get_competition_player_car()->car_group_type;
			car_group_highlighted_function(car_group_button[selected_car_group], 0);
			start_car_selection();
		}
		else if (car_ui_module_type == 0x1d)
		{
			NETWORK_SESSION *session = get_network_race_session();

			if (session)
			{
				selected_car_group = get_network_session_criteria(session, 1);
				car_group_highlighted_function(car_group_button[selected_car_group], 0);
				start_car_selection();
			}
		}
		else
			show_car_groups();
	}
	else
	{
		EVENT_STACK *event = get_event_stack_head();

		if (event)
		{
			if (event->function == car_select_events)
				pop_events(event->function);
			event = get_event_stack_head();
			if (event && event->function == ui_player_two_events)
				pop_events(event->function);
		}
		car_screen_busy = 0;
		destroy_ui_car_model();
	}
}

// FUNCTION: 0x4a9ec0
UI_OBJECT *get_ui_car_screen(void)
{
	return car_screen;
}

// FUNCTION: 0x4a9ed0
void show_car_groups(void)
{
	if (car_model)
		destroy_ui_car_model();
	fn_set_ui_object_drawable[group_window->type](group_window, 1);
	fn_set_ui_object_drawable[car_info_window->type](car_info_window, 0);
	fn_set_ui_object_drawable[carname_window->type](carname_window, 0);
	fn_set_ui_object_drawable[glow->type](glow, 0);
	fn_set_ui_object_virtual_y[car_matrixwindow->type](car_matrixwindow, -0.5f);
	fn_set_ui_object_texture_graphic_enum[car_screen->type](car_screen, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\BKGNDS\\CAR.PSD"));
	reset_ui_object(car_screen);
	set_ui_selected_object(car_group_button[selected_car_group]);
	initialise_screen(group_window, 0x19c, 1, 1);
	initialise_help_bar_system(car_screen, 0x60d);
	car_screen_busy = 0;
}

// FUNCTION: 0x4a9fb0
void leave_car_groups(void)
{
	start_screen_select_animation(group_window);
	set_screen_animation_callback(start_car_selection);
}

// FUNCTION: 0x4a9fd0
void car_group_highlighted_function(UI_OBJECT *obj, int arg)
{
	LINKED_LIST_ELEMENT *element;
	int car_group;
	int row;
	int column;

	if (arg)
		return;
	car_group = fn_get_ui_object_item_number[obj->type](obj);
	row = 0;
	column = 0;
	element = get_car_database()->first_element;
	for (; element; element = element->next)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)(element + 1);

		if (car->approved && car->car_group_type == car_group)
		{
			fn_set_ui_object_drawable[car_icon[row][column]->type](car_icon[row][column], 1);
			fn_set_ui_object_item_number[car_icon[row][column]->type](car_icon[row][column], (int)element);
			fn_set_ui_object_texture_graphic[car_icon[row][column]->type](car_icon[row][column], get_car_selected_livery_graphic(car, car_player_index));
			car_unlocked = get_car_unlocked(element->element_id);
			if (car_unlocked)
			{
				fn_set_ui_object_colour[car_icon[row][column]->type](car_icon[row][column], 0xff, 0xff, 0xff, 0xff);
				fn_set_ui_object_highlighted_colour[car_icon[row][column]->type](car_icon[row][column], 0xff, 0xff, 0xff, 0xff);
			}
			else
			{
				fn_set_ui_object_colour[car_icon[row][column]->type](car_icon[row][column], 0x60, 0x60, 0x60, 0xff);
				fn_set_ui_object_highlighted_colour[car_icon[row][column]->type](car_icon[row][column], 0x60, 0x60, 0x60, 0xff);
			}
			reset_time_values(car_icon[row][column]);
			column++;
			if (column >= NUM_CAR_COLUMNS)
			{
				column = 0;
				row++;
			}
		}
	}
	if (!car_groups_unlocked[car_group])
	{
		fn_set_ui_object_drawable[car_wrong_car->type](car_wrong_car, 1);
		fn_set_ui_object_text[car_wrong_car->type](car_wrong_car, get_text(0x514));
	}
	else
		fn_set_ui_object_drawable[car_wrong_car->type](car_wrong_car, 0);
	while (row < NUM_CAR_ROWS)
	{
		fn_set_ui_object_texture_graphic[car_icon[row][column]->type](car_icon[row][column], 0);
		fn_set_ui_object_drawable[car_icon[row][column]->type](car_icon[row][column], 0);
		fn_set_ui_object_item_number[car_icon[row][column]->type](car_icon[row][column], 0);
		column++;
		if (column >= NUM_CAR_COLUMNS)
		{
			column = 0;
			row++;
		}
	}
	fn_set_ui_object_x_start[group_menu_bar->type](group_menu_bar, fn_get_ui_object_x_end[group_menu_bar->type](group_menu_bar));
	fn_set_ui_object_y_start[group_menu_bar->type](group_menu_bar, fn_get_ui_object_y_end[group_menu_bar->type](group_menu_bar));
	fn_set_ui_object_x_end[group_menu_bar->type](group_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[group_menu_bar->type](group_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(group_menu_bar);
}

// FUNCTION: 0x4aa2d0
void car_group_select_function(UI_OBJECT *obj, int arg)
{
	selected_car_group = fn_get_ui_object_item_number[obj->type](obj);
	if (car_groups_unlocked[selected_car_group])
	{
		play_application_speech_car_group(selected_car_group);
		leave_car_groups();
	}
	else
		reset_ui_object(obj);
}

// FUNCTION: 0x4aa310
void update_car_icon_graphics(void)
{
	LINKED_LIST_ELEMENT *element = get_car_database()->first_element;
	int column = 0;
	int row = 0;

	while (element)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)(element + 1);

		if (car->approved && car->car_group_type == selected_car_group)
		{
			void *graphic = get_car_selected_livery_graphic(car, car_player_index);
			UI_OBJECT *icon = car_icon[row][column];
			int type = icon->type;

			fn_set_ui_object_texture_graphic[type](icon, graphic);
			column++;
			if (column >= NUM_CAR_COLUMNS)
			{
				row++;
				column = 0;
			}
		}
		element = element->next;
	}
}

// FUNCTION: 0x4aa390
void start_car_selection(void)
{
	push_events(consume_events, "Consume Events");
	fn_set_ui_object_texture_graphic_enum[car_screen->type](car_screen, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\GRADB.PSD"));
	fn_set_ui_object_drawable[glow->type](glow, 0);
	fn_set_ui_object_drawable[group_window->type](group_window, 0);
	fn_set_ui_object_virtual_y[car_matrixwindow->type](car_matrixwindow, 0.0f);
	set_ui_object_time_function(car_icon[0][0], car_matrix_time_function);
	reset_time_values(car_matrixwindow);
}

// FUNCTION: 0x4aa420
void car_matrix_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	pop_events(consume_events);
	show_cars();
}

// FUNCTION: 0x4aa440
void show_cars(void)
{
	int id;
	int text;
	int selected;
	int selected_car_valid;
	LINKED_LIST_ELEMENT *selected_car;
	int row;

	car_model_heading = 8.8f;
	text = 0x199;
	selected = 0;
	selected_car = get_gameflow_current_car_element(car_player_index);
	if (get_gameflow_gameflow_type() == 3)
	{
		if (car_player_index == 0)
			text = 0x19a;
		else if (car_player_index == 1)
			text = 0x19b;
	}
	fn_set_ui_object_drawable[car_info_window->type](car_info_window, 1);
	fn_set_ui_object_drawable[carname_window->type](carname_window, 1);
	fn_set_ui_object_drawable[glow->type](glow, 1);
	reset_ui_object(car_screen);
	initialise_screen(car_info_window, text, 1, 1);
	initialise_menubar(carname_menu_bar);
	initialise_help_bar_system(car_screen, 0x1cf);
	push_overlay_events(car_select_events, "UI_CAR step 1 event overlay");
	selected_car_valid = 0;
	if (selected_car)
	{
		DATABASE_CAR *car;

		id = selected_car->element_id;
		car = (DATABASE_CAR *)((unsigned int)selected_car + sizeof(LINKED_LIST_ELEMENT));
		car_unlocked = get_car_unlocked(id);
		if (car_unlocked && selected_car_group == car->car_group_type)
			selected_car_valid = 1;
	}
	for (row = 0; row < NUM_CAR_ROWS; row++)
	{
		int column;

		for (column = 0; column < NUM_CAR_COLUMNS; column++)
		{
			LINKED_LIST_ELEMENT *element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[car_icon[row][column]->type](car_icon[row][column]);

			if (element)
			{
				id = element->element_id;
				if (selected_car_valid)
				{
					if (element == selected_car)
					{
						set_ui_selected_object(car_icon[row][column]);
						selected = 1;
					}
				}
				else if (!selected)
				{
					car_unlocked = get_car_unlocked(id);
					if (car_unlocked)
					{
						set_ui_selected_object(car_icon[row][column]);
						selected = 1;
					}
				}
				car_unlocked = get_car_unlocked(id);
				if (car_unlocked)
					fn_set_ui_object_highlighted_colour[car_icon[row][column]->type](car_icon[row][column], 0xff, 0xff, 0xff, 0xff);
				else
					fn_set_ui_object_highlighted_colour[car_icon[row][column]->type](car_icon[row][column], 0x60, 0x60, 0x60, 0xff);
			}
		}
	}
	if (!selected)
		set_ui_selected_object(car_icon[0][0]);
	fn_set_ui_object_colour_offset_time[glow->type](glow, fn_get_ui_object_position_offset_time[get_ui_selected_object()->type](get_ui_selected_object()));
	reset_colour_time_values(glow);
	fn_set_ui_object_x_start[carname_menu_bar->type](carname_menu_bar, fn_get_ui_object_x_end[carname_object->type](carname_object));
	fn_set_ui_object_y_start[carname_menu_bar->type](carname_menu_bar, fn_get_ui_object_y_end[carname_object->type](carname_object));
	fn_set_ui_object_x_end[carname_menu_bar->type](carname_menu_bar, fn_get_ui_object_x_end[carname_object->type](carname_object));
	fn_set_ui_object_y_end[carname_menu_bar->type](carname_menu_bar, fn_get_ui_object_y_end[carname_object->type](carname_object));
	car_model_x = 10.0f;
	car_model_target_x = 0.75f;
}

// FUNCTION: 0x4aa770
void finish_car_selection(void)
{
	int row;
	int column;

	fn_set_ui_object_virtual_y[car_matrixwindow->type](car_matrixwindow, 0.5f);
	for (row = 0; row < NUM_CAR_ROWS; row++)
	{
		for (column = 0; column < NUM_CAR_COLUMNS; column++)
		{
			if (get_ui_selected_object() != car_icon[row][column])
				reset_time_values(car_icon[row][column]);
			else
			{
				fn_set_ui_object_position_t_value_increment_type[car_icon[row][column]->type](car_icon[row][column], 1);
				reset_time_values(car_icon[row][column]);
				car_icon[row][column]->data.basic->animating_flag[UI_TIME_POSITION] = 0;
				fn_set_ui_object_virtual_y[glow->type](glow, fn_get_ui_object_y_start[glow->type](glow) - 0.5f);
			}
		}
	}
	set_ui_selected_object(glow);
	fn_set_ui_object_colour[car_topspeed_bar->type](car_topspeed_bar, 0xff, 0xff, 0xff, 0);
	fn_set_ui_object_colour[agility_rating_bar->type](agility_rating_bar, 0xff, 0xff, 0xff, 0);
	fn_set_ui_object_colour[car_acceleration_bar->type](car_acceleration_bar, 0xff, 0xff, 0xff, 0);
	fn_set_ui_object_colour[car_weight_bar->type](car_weight_bar, 0xff, 0xff, 0xff, 0);
	start_screen_select_animation(car_info_window);
	set_screen_animation_callback(car_outro_finished);
	car_model_target_x = 10.0f;
	for (column = 0; column < NUM_CAR_COLUMNS && fn_get_ui_object_drawable[car_icon[0][column]->type](car_icon[0][column]); column++);
	set_ui_object_time_function(car_icon[0][column - 1], car_icon_outro_time_function);
	car_outro_finished_flag = 0;
	car_icon_outro_finished_flag = 0;
}

// FUNCTION: 0x4aa910
void car_outro_finished(void)
{
	if (!car_icon_outro_finished_flag)
	{
		car_outro_finished_flag = 1;
		return;
	}
	destroy_ui_car_model();
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4aa930
void car_icon_outro_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	if (!car_outro_finished_flag)
	{
		car_icon_outro_finished_flag = 1;
		return;
	}
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4aa960
void car_highlighted_function(UI_OBJECT *obj, int arg)
{
	char filename[256];
	LINKED_LIST_ELEMENT *element;
	DATABASE_CAR *car;
	float value;
	float x_size;
	float y_size;
	float y;
	float x;

	if (arg)
		return;
	element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[obj->type](obj);
	highlighted_car = element;
	car = (DATABASE_CAR *)(element + 1);
	fn_get_ui_object_colour[obj->type](obj);
	car_unlocked = get_car_unlocked(element->element_id);
	if (car_unlocked)
	{
		int livery = get_driver_profile_selected_car_livery(car_player_index, car->car_id);

		selected_car_livery = get_valid_car_livery_index_from_car_livery_type(car, livery);
		set_gameflow_selected_player_livery(car_player_index, livery);
		update_car_icon_graphics();
	}
	if (car_database_loading)
	{
		if (car_model)
		{
			destruct_game_3d_object(GAME_POOL_UI_3D, car_model);
			car_model = 0;
		}
		if (car_shadow_model)
		{
			destruct_game_3d_object(GAME_POOL_UI_3D, car_shadow_model);
			car_shadow_model = 0;
		}
		unload_object_3d_database(get_game_memory_pool(GAME_POOL_UI_3D_DATABASE), car_database_id, 1);
		car_database_id = INVALID_OBJECT_3D_ID;
		car_database_loading = 0;
		car_database_loaded = 0;
	}
	safe_sprintf(filename, sizeof(filename), "3ddata\\cars\\%s", car->body->object_3d_shape_name);
	car_database_id = start_object_3d_database_load(get_game_memory_pool(GAME_POOL_UI_3D_DATABASE), filename);
	car_database_loading = 1;
	car_database_loaded = 0;
	car_model_data = car;
	if (car_unlocked)
	{
		fn_set_ui_object_text_enum[car_locked_text->type](car_locked_text, 0);
		car_locked_colour = 0xff;
		fn_set_ui_object_colour[glow->type](glow, 0xff, 0xff, 0, 0xff);
	}
	else
	{
		if (!car->challenge_theme_type)
			fn_set_ui_object_text_enum[car_locked_text->type](car_locked_text, 0x4c6);
		else
			fn_set_ui_object_text_enum[car_locked_text->type](car_locked_text, 0x4c7);
		car_locked_colour = 0xac;
		fn_set_ui_object_colour[glow->type](glow, 0xff, 0, 0, 0xff);
	}
	fn_set_ui_object_text_enum[carname_object->type](carname_object, car->text_enum);
	reset_time_values(carname_object);
	if (get_reward_unlocked(REWARD_TYPE_CAR_LIVERY, car->car_id) && car->number_of_liveries > 1 && car_unlocked)
	{
		fn_set_ui_object_drawable[livery_text->type](livery_text, 1);
		fn_set_ui_object_drawable[car_colour_icon->type](car_colour_icon, 1);
	}
	else
	{
		fn_set_ui_object_drawable[livery_text->type](livery_text, 0);
		fn_set_ui_object_drawable[car_colour_icon->type](car_colour_icon, 0);
	}
	if (car_unlocked)
	{
		car_top_speed_rating = get_car_database_car_performance(car, 4);
		car_agility_rating = get_car_database_car_performance(car, 3);
		car_acceleration_rating = get_car_database_car_performance(car, 1);
		car_weight_rating = get_car_database_car_performance(car, 5);
		set_ui_object_time_function(car_topspeed_bar, rating_bar_time_function);
		set_ui_object_time_function(agility_rating_bar, rating_bar_time_function);
		set_ui_object_time_function(car_acceleration_bar, rating_bar_time_function);
		set_ui_object_time_function(car_weight_bar, rating_bar_time_function);
		set_ui_object_offset_time(car_topspeed_bar, 0.0f);
		set_ui_object_offset_time(agility_rating_bar, 0.1f);
		set_ui_object_offset_time(car_acceleration_bar, 0.2f);
		set_ui_object_offset_time(car_weight_bar, 0.3f);
		set_ui_object_time_length(car_topspeed_bar, 0.15f);
		set_ui_object_time_length(agility_rating_bar, 0.15f);
		set_ui_object_time_length(car_acceleration_bar, 0.15f);
		set_ui_object_time_length(car_weight_bar, 0.15f);
		fn_set_ui_object_x_size_start[car_topspeed_bar->type](car_topspeed_bar, 0.0f);
		fn_set_ui_object_x_size_start[agility_rating_bar->type](agility_rating_bar, 0.0f);
		fn_set_ui_object_x_size_start[car_acceleration_bar->type](car_acceleration_bar, 0.0f);
		fn_set_ui_object_x_size_start[car_weight_bar->type](car_weight_bar, 0.0f);
		fn_set_ui_object_x_size_end[car_topspeed_bar->type](car_topspeed_bar, 1.0f);
		fn_set_ui_object_x_size_end[agility_rating_bar->type](agility_rating_bar, 1.0f);
		fn_set_ui_object_x_size_end[car_acceleration_bar->type](car_acceleration_bar, 1.0f);
		fn_set_ui_object_x_size_end[car_weight_bar->type](car_weight_bar, 1.0f);
		fn_set_ui_object_colour_start[car_topspeed_bar->type](car_topspeed_bar, 0xff, 0xff, 0xff, 0);
		fn_set_ui_object_colour_start[agility_rating_bar->type](agility_rating_bar, 0xff, 0xff, 0xff, 0);
		fn_set_ui_object_colour_start[car_acceleration_bar->type](car_acceleration_bar, 0xff, 0xff, 0xff, 0);
		fn_set_ui_object_colour_start[car_weight_bar->type](car_weight_bar, 0xff, 0xff, 0xff, 0);
		fn_set_ui_object_colour_end[car_topspeed_bar->type](car_topspeed_bar, 0xff, 0xff, 0xff, 0xff);
		fn_set_ui_object_colour_end[agility_rating_bar->type](agility_rating_bar, 0xff, 0xff, 0xff, 0xff);
		fn_set_ui_object_colour_end[car_acceleration_bar->type](car_acceleration_bar, 0xff, 0xff, 0xff, 0xff);
		fn_set_ui_object_colour_end[car_weight_bar->type](car_weight_bar, 0xff, 0xff, 0xff, 0xff);
		reset_time_values(car_topspeed_bar);
		reset_time_values(agility_rating_bar);
		reset_time_values(car_acceleration_bar);
		reset_time_values(car_weight_bar);
		fn_set_ui_object_drawable[car_topspeed_bar->type](car_topspeed_bar, 1);
		fn_set_ui_object_drawable[agility_rating_bar->type](agility_rating_bar, 1);
		fn_set_ui_object_drawable[car_acceleration_bar->type](car_acceleration_bar, 1);
		fn_set_ui_object_drawable[car_weight_bar->type](car_weight_bar, 1);
	}
	else
	{
		fn_set_ui_object_drawable[car_topspeed_bar->type](car_topspeed_bar, 0);
		fn_set_ui_object_drawable[agility_rating_bar->type](agility_rating_bar, 0);
		fn_set_ui_object_drawable[car_acceleration_bar->type](car_acceleration_bar, 0);
		fn_set_ui_object_drawable[car_weight_bar->type](car_weight_bar, 0);
	}
	value = fn_get_ui_object_virtual_x[obj->type](obj);
	value = fn_get_ui_object_virtual_y[obj->type](obj);
	x = (float)floor(fn_get_ui_object_highlighted_x_end[obj->type](obj) * get_screen_width(main_screen));
	y = (float)floor(fn_get_ui_object_highlighted_y_end[obj->type](obj) * get_screen_height(main_screen));
	x_size = (float)floor(fn_get_ui_object_highlighted_x_size_end[obj->type](obj) * get_screen_width(main_screen));
	y_size = (float)floor(fn_get_ui_object_highlighted_y_size_end[obj->type](obj) * get_screen_height(main_screen));
	x -= 4.0f;
	y -= 4.0f;
	x_size += 8.0f;
	if (obj) { }	/* the same */
	y_size += 8.0f;
	x += 0.05f;
	y += 0.05f;
	x_size += 0.05f;
	y_size += 0.05f;
	x /= get_screen_width(main_screen);
	y /= get_screen_height(main_screen);
	x_size /= get_screen_width(main_screen);
	y_size /= get_screen_height(main_screen);
	fn_set_ui_object_virtual_x[glow->type](glow, x);
	fn_set_ui_object_virtual_y[glow->type](glow, y);
	fn_set_ui_object_virtual_x_size[glow->type](glow, x_size);
	fn_set_ui_object_virtual_y_size[glow->type](glow, y_size);
	reset_position_time_values(glow);
	reset_size_time_values(glow);
	change_draw_order_to_draw_last(glow);
	change_draw_order_to_draw_last(obj);
}

// FUNCTION: 0x4ab100
void car_select_function(UI_OBJECT *obj, int arg)
{
	LINKED_LIST_ELEMENT *element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[obj->type](obj);
	int option = UI_DATA_PLAYER_ONE_CAR;

	car_unlocked = get_car_unlocked(element->element_id);
	if (car_player_index == 1)
		option = UI_DATA_PLAYER_TWO_CAR;
	if (car_unlocked)
	{
		int number_of_players;

		add_ui_data_item_int(get_ui_data_output_ptr(), option, (int)element);
		if (car_player_index == 0)
			selected_car_element = element;
		play_application_direct_speech(((DATABASE_CAR *)((unsigned int)element + sizeof(LINKED_LIST_ELEMENT)))->speech_type);
		pop_events(car_select_events);
		if (car_database_loading && !car_model)
			destroy_ui_car_model();
		car_player_index = 1 + car_player_index;
		number_of_players = 1;
		if (get_gameflow_gameflow_type() == 3)
			number_of_players = 2;
		if (number_of_players <= car_player_index)
			finish_car_selection();
		else
			show_cars();
	}
	else
		ui_select_sound_effect = 9;
}

// FUNCTION: 0x4ab1d0
void car_select_events(void)
{
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_C, 0), EVENT_TYPE_PRESSED, car_livery_event, 0);
	if (car_ui_module_type == UI_MODULE_COMPETITION_CAR_SELECT)
		return;
	if (get_gameflow_current_ui_module_type() == 0x1d)
		return;
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_ESCAPE, 0), EVENT_TYPE_PRESSED, car_back_event, 0);
	set_control_event(create_control_object(-1, CONTROL_TYPE_JOYSTICK, 9, 1, 0), EVENT_TYPE_PRESSED, car_back_event, 0);
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_BACK, 0), EVENT_TYPE_PRESSED, car_back_event, 0);
}

// FUNCTION: 0x4ab290
void car_back_event(EVENT *event)
{
	pop_events(car_select_events);
	car_player_index = 0;
	car_screen_busy = 0;
	show_car_groups();
	play_application_2d_sound_effect(2);
}

// FUNCTION: 0x4ab2c0
void car_livery_event(EVENT *event)
{
	UI_OBJECT *obj = get_ui_selected_object();
	LINKED_LIST_ELEMENT *element;
	DATABASE_CAR *car;

	if (!obj)
		return;
	element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[obj->type](obj);
	car = (DATABASE_CAR *)(element + 1);
	car_unlocked = get_reward_unlocked(REWARD_TYPE_CAR, car->car_id);
	if (get_reward_unlocked(REWARD_TYPE_CAR_LIVERY, car->car_id) && car->number_of_liveries > 1 && car_model && car_unlocked)
	{
		int livery;
		void *graphic;

		selected_car_livery++;
		if (selected_car_livery >= car->number_of_liveries)
			selected_car_livery = 0;
		livery = car->liveries[selected_car_livery].type;
		set_gameflow_selected_player_livery(car_player_index, livery);
		set_driver_profile_selected_car_livery(car_player_index, car->car_id, livery);
		graphic = get_car_selected_livery_graphic(car, car_player_index);
		fn_set_ui_object_texture_graphic[obj->type](obj, graphic);
		play_application_2d_sound_effect(1);
		create_ui_car_model();
	}
	else
		play_application_2d_sound_effect(9);
}

// FUNCTION: 0x4ab3c0
void rating_bar_time_function(UI_OBJECT *obj, int arg)
{
	float value;
	float x_size;

	set_ui_object_time_function(obj, 0);
	set_ui_object_offset_time(obj, 0.0f);
	fn_set_ui_object_colour[obj->type](obj, 0xff, 0xff, 0xff, 0xff);
	fn_set_ui_object_x_size_start[obj->type](obj, 1.0f);
	value = 0.0f;
	if (obj == car_topspeed_bar)
		value = car_top_speed_rating;
	else if (obj == car_weight_bar)
		value = car_weight_rating;
	else if (obj == agility_rating_bar)
		value = car_agility_rating;
	else if (obj == car_acceleration_bar)
		value = car_acceleration_rating;
	else
	{
#line 2086 "\fr3\source\ui\ui_scrns\ui_car.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("unhandled rating_bar_time_function");
	}
	value += 0.05f;
	x_size = (int)(value * 8.0f) * 0.125f;
	fn_set_ui_object_x_size_end[obj->type](obj, x_size);
	reset_time_values(obj);
}

// FUNCTION: 0x4ab4c0
void car_glow_notify_function(UI_OBJECT *obj, int arg)
{
}

// FUNCTION: 0x4ab4d0
int get_ui_car_flag(void)
{
	return car_screen_busy;
}

// FUNCTION: 0x4ab4e0
void car_model_draw_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[car_info_window->type](car_info_window))
		return;
	if (car_model)
	{
		VIEWPOINT object_viewpoint;
		VIEWPOINT centre;
		OBJECT_3D_BOUNDS *bounds;
		float light_pitch;
		float light_heading;
		float ambient_intensity;
		RGB_COLOUR ambient_colour;
		RGB_COLOUR light_colour;

		end_2d_rendering();
		if (car_locked_colour != 0xff)
		{
			ambient_colour.r = 0x5a;
			ambient_colour.g = 0x5a;
			ambient_colour.b = 0x64;
			ambient_colour.a = 0xff;
			ambient_intensity = 0.5f;
			light_colour.r = 0xa0;
			light_colour.g = 0xa0;
			light_colour.b = 0xa0;
			light_colour.a = 0xff;
		}
		else
		{
			ambient_colour.r = 0x80;
			ambient_colour.g = 0x80;
			ambient_colour.b = 0x8c;
			ambient_colour.a = 0xff;
			ambient_intensity = 1.0f;
			light_colour.r = 0xc0;
			light_colour.g = 0xc0;
			light_colour.b = 0xc0;
			light_colour.a = 0xff;
		}
		light_pitch = RAD(-85.0f);
		light_heading = RAD(-30.0f);
		set_3d_ambient_light(main_3d_env, ambient_colour, ambient_intensity);
		set_3d_main_light_with_angles(main_3d_env, light_colour, 1.0f, light_heading, light_pitch);
		bounds = get_object_3d_bounding_box(car_model->id);
		set_4d_identity_matrix(&centre);
		centre.position.x = -(bounds->xmin + bounds->xmax) * 0.5f;
		centre.position.y = 0.0f;
		centre.position.z = -(bounds->zmin + bounds->zmax) * 0.5f;
		centre.position.w = 1.0f;
		get_4d_transformation_matrix(&object_viewpoint, car_model_heading, 0.0f, 0.0f, car_model_x, car_model_y, car_model_z);
		set_4d_identity_matrix(&vis_vp);
		get_4d_transformation_matrix(&vis_vp, 0.0f, RAD(-4.34f), 0.0f, 0.0f, 0.0f, -8.0f);
		car_model_heading += frame_time * RAD(10.0f);
		if (car_model_x > car_model_target_x)
		{
			car_model_x -= frame_time * CAR_ZOOM_SPEED;
			if (car_model_x < car_model_target_x)
				car_model_x = car_model_target_x;
		}
		if (car_model_x < car_model_target_x)
		{
			car_model_x += frame_time * CAR_ZOOM_SPEED;
			if (car_model_x > car_model_target_x)
				car_model_x = car_model_target_x;
		}
		create_application_render_target(0, RENDER_TARGET_MAIN);
		set_application_render_target_drawable(0, RENDER_TARGET_MAIN, 1);
		set_application_render_target_viewpoint(0, RENDER_TARGET_MAIN, &vis_vp);
		set_application_render_target_subject_viewpoint(0, RENDER_TARGET_MAIN, &vis_vp);
		set_application_render_target_draw_area(0, RENDER_TARGET_MAIN, 0.0f, 0.0f, 1.0f, 1.0f);
		set_application_render_target_view_angle(0, RENDER_TARGET_MAIN, RAD(65.0f), VIEW_ANGLE_MODE_4_3);
		set_application_render_target_aspect(0, RENDER_TARGET_MAIN, 4.0f, 3.0f);
		update_render_target_system();
		if (car_model)
		{
			multiply_4d_matrix_matrix(&car_model->vp, &centre, &object_viewpoint);
			car_model->vp.yv.x = -car_model->vp.yv.x;
			car_model->vp.yv.y = -car_model->vp.yv.y;
			car_model->vp.yv.z = -car_model->vp.yv.z;
			car_model->vp.yv.w = -car_model->vp.yv.w;
			car_model->unknown_70_1 = 1;
			car_model->translucency = 32;
			car_model->translucent = 1;
			draw_application_3d_object_instance(car_model);
			if (car_shadow_model)
			{
				set_3d_ambient_light(main_3d_env, sys_col_black, 0.0f);
				set_3d_main_light_with_angles(main_3d_env, sys_col_black, 1.0f, light_heading, light_pitch);
				multiply_4d_matrix_matrix(&car_shadow_model->vp, &centre, &object_viewpoint);
				car_shadow_model->unknown_70_1 = 0;
				car_shadow_model->translucency = 255;
				car_shadow_model->translucent = 0;
				draw_application_3d_object_instance(car_shadow_model);
				set_3d_ambient_light(main_3d_env, ambient_colour, ambient_intensity);
				set_3d_main_light_with_angles(main_3d_env, light_colour, 1.0f, light_heading, light_pitch);
			}
			multiply_4d_matrix_matrix(&car_model->vp, &centre, &object_viewpoint);
			car_model->unknown_70_1 = 0;
			car_model->translucency = 255;
			car_model->translucent = 0;
			draw_application_3d_object_instance(car_model);
		}
		destroy_application_render_target(0, RENDER_TARGET_MAIN);
		if (!begin_2d_rendering())
		{
#line 2506 "\fr3\source\ui\ui_scrns\ui_car.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to resume 2d scene for the UI");
		}
	}
	else if (highlighted_car)
	{
		car_unlocked = get_car_unlocked(highlighted_car->element_id);
		if (car_unlocked && car_database_loading && !car_database_loaded && get_object_3d_database_loaded(car_database_id))
		{
			car_database_loaded = 1;
			create_ui_car_model();
		}
	}
}

// FUNCTION: 0x4ab930
void create_ui_car_model(void)
{
	char shadow_name[256];
	int move = 1;
	DATABASE_CAR *car;
	object_3d_id_number id;
	object_3d_id_number shadow_id;
	DATABASE_BODY *body;

	if (car_model)
	{
		destruct_game_3d_object(GAME_POOL_UI_3D, car_model);
		car_model = 0;
		move = 0;
	}
	if (car_shadow_model)
	{
		destruct_game_3d_object(GAME_POOL_UI_3D, car_shadow_model);
		car_shadow_model = 0;
	}
	car = car_model_data;
	body = car->body;
	id = get_object_3d_id_from_name(car_database_id, body->object_3d_shape_name);
	car_model = construct_game_3d_object(GAME_POOL_UI_3D, id);
	safe_sprintf(shadow_name, sizeof(shadow_name), "%s_SHADOW", body->object_3d_shape_name);
	shadow_id = get_object_3d_id_from_name(car_database_id, shadow_name);
	if (OBJECT_3D_ID_VALID(shadow_id))
		car_shadow_model = construct_game_3d_object(GAME_POOL_UI_3D, shadow_id);
	set_car_model_livery(car_model, body, get_driver_profile_selected_car_livery(car_player_index, car->car_id));
	set_object_3d_texture_cache_information(get_game_memory_pool(GAME_POOL_UI_3D), car_model);
	if (car_shadow_model)
		set_object_3d_texture_cache_information(get_game_memory_pool(GAME_POOL_UI_3D), car_shadow_model);
	set_car_model_parts(car_database_id);
	if (move)
	{
		OBJECT_3D_BOUNDS *bounds = get_object_3d_collision_bounds(id);
		float length = bounds->zmax - bounds->zmin;

		length = CLAMP(length, 4.2f, 6.5f);
		car_model_z = -((6.2f - length) * 1.1f);
		car_model_y = -0.8f - car_model_z * 0.1f;
		car_model_x = 10.0f;
	}
}

/* Lights off, no exhausts, and the wheels standing still. */
// FUNCTION: 0x4abb30
void set_car_model_parts(object_3d_id_number id)
{
	char name[32];
	int i;

	set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, "HEADLIGHTS_ON"), 0);
	set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, "HEADLIGHTS_OFF"), 1);
	set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, "BRAKE_LIGHTS_ON"), 0);
	set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, "BRAKE_LIGHTS_OFF"), 1);
	set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, "REVERSE_LIGHTS_ON"), 0);
	set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, "REVERSE_LIGHTS_OFF"), 1);
	for (i = 0; i < NUM_EXHAUSTS; i++)
	{
		safe_sprintf(name, sizeof(name), "LEFT_EXHAUST_%d", i + 1);
		set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, name), 0);
		safe_sprintf(name, sizeof(name), "RIGHT_EXHAUST_%d", i + 1);
		set_car_model_part_visible(car_model, get_object_3d_sub_object_id_from_name(id, name), 0);
	}
	for (i = 0; i < NUM_WHEELS; i++)
	{
		object_3d_id_number wheel_id = get_object_3d_sub_object_id_from_name(id, car_wheel_names[i]);
		int depth = 0;

		if (OBJECT_3D_ID_VALID(wheel_id))
		{
			OBJECT_3D_SUB_OBJECT_SEARCH_DATA wheel_search;

			wheel_search.search_object = car_model;
			wheel_search.search_depth = depth;
			wheel_search.sub_object_id = wheel_id;
			while (find_object_3d_sub_object(&wheel_search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
			{
				OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;

				wheel_search.result_sub_object->unknown_2c = 0.0f;
				depth++;
				wheel_search.search_object = car_model;
				wheel_search.search_depth = depth;
				wheel_search.sub_object_id = wheel_id;
				search.search_depth = 0;
				search.sub_object_id = get_object_3d_sub_object_id_from_name(id, "WHEEL_STATIC");
				if (find_object_3d_sub_object_from_sub_object(&wheel_search, &search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
					search.result_sub_object->visible = 1;
				search.search_depth = 0;
				search.sub_object_id = get_object_3d_sub_object_id_from_name(id, "WHEEL_MOVING");
				if (find_object_3d_sub_object_from_sub_object(&wheel_search, &search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
					search.result_sub_object->visible = 0;
			}
		}
	}
}

/* Shows or hides every copy of a part. */
// FUNCTION: 0x4abd60
void set_car_model_part_visible(INSTANCE_3D *instance, object_3d_id_number id, int visible)
{
	if (OBJECT_3D_ID_VALID(id))
	{
		OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;
		int depth = 0;

		search.search_object = instance;
		search.search_depth = depth;
		search.sub_object_id = id;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			search.result_sub_object->visible = visible;
			depth++;
			search.search_object = instance;
			search.search_depth = depth;
			search.sub_object_id = id;
		}
	}
}

// FUNCTION: 0x4abde0
void destroy_ui_car_model(void)
{
	if (car_model)
	{
		destruct_game_3d_object(GAME_POOL_UI_3D, car_model);
		car_model = 0;
	}
	if (car_shadow_model)
	{
		destruct_game_3d_object(GAME_POOL_UI_3D, car_shadow_model);
		car_shadow_model = 0;
	}
	if (car_database_loading)
	{
		unload_object_3d_database(get_game_memory_pool(GAME_POOL_UI_3D_DATABASE), car_database_id, 1);
		car_database_id = INVALID_OBJECT_3D_ID;
		car_database_loading = 0;
		car_database_loaded = 0;
		car_model_data = 0;
	}
}

// FUNCTION: 0x4abe70
void set_car_model_livery(INSTANCE_3D *instance, DATABASE_BODY *body, int livery)
{
	object_3d_id_number id = instance->id;
	object_3d_id_number livery_id = get_object_3d_livery_id_from_name(id, car_livery_type_names[livery]);
	unsigned char has_livery = get_object_3d_scene_references_livery_id(id, livery_id);

	if (has_livery)
		set_object_3d_livery_id(instance, livery_id);
	else
		problem_log_printf("No livery %s for %s", car_livery_type_names[livery], body->name);
}

/* The Model T can always be chosen in a competition. */
// FUNCTION: 0x4abee0
int get_car_unlocked(int id)
{
	int unlocked = get_reward_unlocked(REWARD_TYPE_CAR, id);

	if (car_ui_module_type == UI_MODULE_COMPETITION_CAR_SELECT && id == model_t_id)
		unlocked = 1;
	return unlocked;
}

// FUNCTION: 0x4abf10
int get_car_group_available(int car_group, int game_type)
{
	if (car_group == 5 && (game_type == GAME_TYPE_SECONDS_OUT || game_type == GAME_TYPE_DRIVING_SKILLS || game_type == GAME_TYPE_DUEL ||
		game_type == GAME_TYPE_RELAY || game_type == GAME_TYPE_TIMEATTACK || game_type == GAME_TYPE_DRAFTING || game_type == GAME_TYPE_OVERTAKE))
		return 0;
	return 1;
}
