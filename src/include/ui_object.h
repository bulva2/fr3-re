/* \modules5\ui: the UI objects (areas, texts, buttons, lists, screens). Header name is ours; types, tables and functions
   are FR2's unless named by address, except for everything about blur, which FR3 added.
   The tables are laid out by the compiler according to their names and their place in this header, so the order of all the
   declarations here matters: fill a gap with another declaration when one is removed. */
#ifndef UI_OBJECT_H
#define UI_OBJECT_H

#include <stddef.h>

/* The types FR3 has; FR2 also had UI_TYPE_MOVIE. */
enum UI_OBJECT_TYPES
{
	UI_TYPE_UNKNOWN,
	UI_TYPE_AREA,
	UI_TYPE_BASIC,
	UI_TYPE_BUTTON,
	UI_TYPE_GRAPHIC,
	UI_TYPE_TEXT,
	UI_TYPE_SCREEN,
	UI_TYPE_LIST_BOX,
	NUM_UI_TYPES
};

enum UI_OBJECT_STATES
{
	UI_OBJECT_STATE_OFF,
	UI_OBJECT_STATE_ON,
	UI_OBJECT_STATE_HIGHLIGHTED,
	UI_OBJECT_STATE_UNKNOWN,
	UI_OBJECT_STATE_INVALID
};

/* Values of an object's notify_on: when its function is called. */
enum NOTIFY_TYPES
{
	NOTIFY_TYPE_NONE,
	NOTIFY_TYPE_BUTTON_DOWN,
	NOTIFY_TYPE_BUTTON_UP,
	NOTIFY_TYPE_BUTTON_EITHER,
	NOTIFY_TYPE_DISPLAYED,
	NOTIFY_TYPE_REMOVED,
	NOTIFY_TYPE_CONTINUAL,
	NOTIFY_TYPE_ANIMATION_FINISHED,
	NOTIFY_TYPE_FUNCTION_CALLED,
	NOTIFY_TYPE_END
};

enum SCREEN_POP_TYPES
{
	SCREEN_POP_ACTUAL,
	SCREEN_POP_STACK_MAINTANANCE
};

/* What an object animates; indexes the time arrays of BASIC_UI_OBJECT. The names are ours. */
enum UI_TIME_TYPES
{
	UI_TIME_BLUR,
	UI_TIME_COLOUR,
	UI_TIME_POSITION,
	UI_TIME_SIZE,
	NUM_UI_TIME_TYPES
};

#include <rgb.h>

typedef struct UI_OBJECT
{
	int type;
	union
	{
		void *data;
		struct AREA_UI_OBJECT *area;
		struct BASIC_UI_OBJECT *basic;
		struct BUTTON_UI_OBJECT *button;
		struct GRAPHIC_UI_OBJECT *graphic;
		struct LIST_UI_OBJECT *list;
		struct SCREEN_UI_OBJECT *screen;
		struct TEXT_UI_OBJECT *text;
	} data;
	struct UI_OBJECT *succ;
	struct UI_OBJECT *pred;
	struct UI_OBJECT *stack_head;
	struct UI_OBJECT *stack_next;
	struct UI_OBJECT *stack_prev;
	short stack_id;
} UI_OBJECT;

/* state is one of UI_OBJECT_STATES. */
typedef void (*UI_OBJECT_FUNCTION)(UI_OBJECT *obj);
typedef void (*UI_OBJECT_NOTIFY_FUNCTION)(UI_OBJECT *obj, int state);

typedef struct BASIC_UI_OBJECT
{
	float precalc_x;
	float precalc_y;
	float precalc_x_size;
	float precalc_y_size;
	float x_end;
	float x_start;
	float y_end;
	float y_start;
	float x_size_end;
	float y_size_end;
	float x_size_start;
	float y_size_start;
	float precalc_highlighted_x;
	float precalc_highlighted_y;
	float precalc_highlighted_x_size;
	float precalc_highlighted_y_size;
	float highlighted_x_end;
	float highlighted_x_start;
	float highlighted_y_end;
	float highlighted_y_start;
	float highlighted_x_size_end;
	float highlighted_y_size_end;
	float highlighted_x_size_start;
	float highlighted_y_size_start;
	float precalc_selected_x;
	float precalc_selected_y;
	float precalc_selected_x_size;
	float precalc_selected_y_size;
	float selected_x_end;
	float selected_x_start;
	float selected_y_end;
	float selected_y_start;
	float selected_x_size_end;
	float selected_y_size_end;
	float selected_x_size_start;
	float selected_y_size_start;
	UI_OBJECT *association;
	UI_OBJECT *parent;
	UI_OBJECT *child;
	UI_OBJECT *next;
	UI_OBJECT *prev;
	unsigned int disabled : 1;
	unsigned int highlighted : 1;
	unsigned int virtual_coords : 1;
	unsigned int state : 2;
	unsigned int drawable : 1;
	unsigned int clear : 1;
	unsigned int list_item : 1;
	unsigned int highlighted_notify_on : 4;
	unsigned int notify_on : 4;
	unsigned int sound_notify_on : 4;
	unsigned char animating_flag[NUM_UI_TIME_TYPES];
	unsigned char t_value_increment_type[NUM_UI_TIME_TYPES];
	int item_number;
	int item_number2;
	wchar_t *object_id;
	float t[NUM_UI_TIME_TYPES];
	float start_time[NUM_UI_TIME_TYPES];
	float offset_time[NUM_UI_TIME_TYPES];
	float time_length[NUM_UI_TIME_TYPES];
	UI_OBJECT_NOTIFY_FUNCTION function;
	UI_OBJECT_NOTIFY_FUNCTION draw_function;
	UI_OBJECT_NOTIFY_FUNCTION highlighted_function;
	UI_OBJECT_NOTIFY_FUNCTION time_function[NUM_UI_TIME_TYPES];
	void *sound_effect;
} BASIC_UI_OBJECT;

typedef struct AREA_UI_OBJECT
{
	BASIC_UI_OBJECT basic;
	float blur_end;
	float blur_start;
	float x_graphic_offset;
	float y_graphic_offset;
	float x_justify_offset;
	float y_justify_offset;
	float tab_width;
	float text_rotation;
	unsigned int additive_graphic : 1;
	unsigned int autosize : 1;
	unsigned int stretch_graphic : 1;
	unsigned int x_flip_graphic : 1;
	unsigned int y_flip_graphic : 1;
	unsigned int graphic_type : 3;
	unsigned int text_render_mode : 3;
	unsigned int text_justify : 4;
	unsigned int text_word_wrap : 1;
	signed char selected_font_type;
	signed char highlighted_font_type;
	signed char font_type;
	float font_size_end;
	float font_size_start;
	float highlighted_font_size_end;
	float highlighted_font_size_start;
	float selected_font_size_end;
	float selected_font_size_start;
	wchar_t *text;
	int text_enum;
	void *texture_graphic;
	void *selected_texture_graphic;
	void *highlighted_texture_graphic;
	int texture_graphic_enum;
	RGB_COLOUR colour_end;
	RGB_COLOUR colour_start;
	RGB_COLOUR highlighted_colour_end;
	RGB_COLOUR highlighted_colour_start;
	RGB_COLOUR selected_colour_end;
	RGB_COLOUR selected_colour_start;
	RGB_COLOUR font_colour_end;
	RGB_COLOUR font_colour_start;
	RGB_COLOUR highlighted_font_colour_end;
	RGB_COLOUR highlighted_font_colour_start;
	RGB_COLOUR selected_font_colour_end;
	RGB_COLOUR selected_font_colour_start;
} AREA_UI_OBJECT;

typedef struct BUTTON_UI_OBJECT
{
	AREA_UI_OBJECT area;
	UI_OBJECT *left_connection;
	UI_OBJECT *right_connection;
	UI_OBJECT *up_connection;
	UI_OBJECT *down_connection;
	UI_OBJECT *link_1b4;
} BUTTON_UI_OBJECT;

typedef struct GRAPHIC_UI_OBJECT
{
	BASIC_UI_OBJECT basic;
	float x_graphic_offset;
	float y_graphic_offset;
	unsigned int autosize : 1;
	unsigned int stretch_graphic : 1;
	unsigned int x_flip_graphic : 1;
	unsigned int y_flip_graphic : 1;
	unsigned int graphic_type : 3;
	void *texture_graphic;
	void *selected_texture_graphic;
	void *highlighted_texture_graphic;
	int texture_graphic_enum;
	RGB_COLOUR colour_end;
	RGB_COLOUR colour_start;
	RGB_COLOUR highlighted_colour_end;
	RGB_COLOUR highlighted_colour_start;
	RGB_COLOUR selected_colour_end;
	RGB_COLOUR selected_colour_start;
} GRAPHIC_UI_OBJECT;

typedef struct LIST_UI_OBJECT
{
	AREA_UI_OBJECT area;
	float y_space;
} LIST_UI_OBJECT;

typedef struct SCREEN_UI_OBJECT
{
	AREA_UI_OBJECT area;
	int screen_id;
} SCREEN_UI_OBJECT;

typedef struct TEXT_UI_OBJECT
{
	BASIC_UI_OBJECT basic;
	float x_justify_offset;
	float y_justify_offset;
	float tab_width;
	float text_rotation;
	unsigned int text_render_mode : 3;
	unsigned int text_justify : 4;
	unsigned int text_word_wrap : 1;
	signed char selected_font_type;
	signed char highlighted_font_type;
	signed char font_type;
	float font_size_end;
	float font_size_start;
	float highlighted_font_size_end;
	float highlighted_font_size_start;
	float selected_font_size_end;
	float selected_font_size_start;
	wchar_t *text;
	int text_enum;
	RGB_COLOUR font_colour_end;
	RGB_COLOUR font_colour_start;
	RGB_COLOUR highlighted_font_colour_end;
	RGB_COLOUR highlighted_font_colour_start;
	RGB_COLOUR selected_font_colour_end;
	RGB_COLOUR selected_font_colour_start;
} TEXT_UI_OBJECT;

/* Per-type function tables, indexed by the object's type: ui_sys/ui_funcs/ fills them with defaults, then each type's
   overload_X_ui_object_Y_functions puts in its own. */
typedef void (*CREATE_UI_OBJECT_FUNCTION)(UI_OBJECT *obj, int type, void *args);
typedef void (*SET_UI_OBJECT_LINK_FUNCTION)(UI_OBJECT *obj, UI_OBJECT *obj2);
typedef UI_OBJECT *(*GET_UI_OBJECT_LINK_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_INT_FUNCTION)(UI_OBJECT *obj, int value);
typedef int (*GET_UI_OBJECT_INT_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_FLOAT_FUNCTION)(UI_OBJECT *obj, float value);
typedef float (*GET_UI_OBJECT_FLOAT_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_COLOUR_FUNCTION)(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha);
typedef RGB_COLOUR (*GET_UI_OBJECT_COLOUR_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_REAL_COLOUR_FUNCTION)(UI_OBJECT *obj, unsigned char blue, unsigned char green, unsigned char red, unsigned char alpha);
typedef void (*GET_UI_OBJECT_REAL_COLOUR_FUNCTION)(UI_OBJECT *obj, unsigned char *blue, unsigned char *green, unsigned char *red, unsigned char *alpha);
typedef void (*SET_UI_OBJECT_TEXT_FUNCTION)(UI_OBJECT *obj, wchar_t *text);
typedef wchar_t *(*GET_UI_OBJECT_TEXT_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_GRAPHIC_FUNCTION)(UI_OBJECT *obj, void *graphic);
typedef void *(*GET_UI_OBJECT_GRAPHIC_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_SOUND_EFFECT_FUNCTION)(UI_OBJECT *obj, void *sound_effect);
typedef void *(*GET_UI_OBJECT_SOUND_EFFECT_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_FUNCTION_FUNCTION)(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function);
typedef UI_OBJECT_NOTIFY_FUNCTION (*GET_UI_OBJECT_FUNCTION_FUNCTION)(UI_OBJECT *obj);
typedef int (*CALL_UI_OBJECT_FUNCTION)(UI_OBJECT *obj, int state);

/* general functions */
extern void increase_ui_object_counter(void);
extern void decrease_ui_object_counter(void);
extern UI_OBJECT *create_ui_object(int type, ...);
extern void destroy_ui_object(UI_OBJECT *obj);
extern void set_ui_object_create_default_functions(void);
extern void set_ui_object_draw_default_functions(void);

/* ui_sys/ui_funcs/ui_links.c: the tables */
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_association[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_association[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_parent[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_parent[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_child[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_child[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_next[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_next[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_prev[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_prev[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_left_connection[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_left_connection[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_right_connection[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_right_connection[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_up_connection[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_up_connection[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_down_connection[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_down_connection[];
extern SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_link_1b4[];
extern GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_link_1b4[];

/* ui_sys/ui_funcs/ui_links.c */
extern void set_ui_object_links_default_functions(void);

/* ui_sys/ui_funcs/ui_pos.c: the tables */
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_cx[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_cx[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_cy[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_cy[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_x[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_x[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_y[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_y[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_x_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_x_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_y_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_y_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_x_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_x_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_y_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_y_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_cx[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_cx[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_cy[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_cy[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_x[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_x[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_y[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_y[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_x_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_x_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_y_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_y_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_x_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_x_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_y_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_y_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_cx[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_cx[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_cy[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_cy[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_x[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_x[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_y[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_y[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_x_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_x_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_y_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_y_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_x_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_x_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_y_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_y_start[];

/* ui_sys/ui_funcs/ui_pos.c, ui_obj/basic/ba_pos.c */
extern void set_ui_object_position_default_functions(void);
extern float get_ui_object_x_wrt_state(UI_OBJECT *obj);
extern float get_ui_object_y_wrt_state(UI_OBJECT *obj);

/* ui_sys/ui_funcs/ui_flags.c: the tables */
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_state[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_state[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_drawable[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_drawable[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_autosize[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_autosize[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_moveable[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_moveable[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_resizeable[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_resizeable[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_list_item[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_list_item[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_item_number[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_item_number[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_item_number2[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_item_number2[];
extern SET_UI_OBJECT_TEXT_FUNCTION fn_set_ui_object_id[];
extern GET_UI_OBJECT_TEXT_FUNCTION fn_get_ui_object_id[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_clear[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_clear[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_disabled[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_disabled[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_global[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_global[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_list_box_y_space[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_list_box_y_space[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_virtual_coords[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_virtual_coords[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_highlighted[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_highlighted[];
extern SET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_set_ui_object_start_real_colour[];
extern GET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_get_ui_object_start_real_colour[];
extern SET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_set_ui_object_end_real_colour[];
extern GET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_get_ui_object_end_real_colour[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_t_value[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_t_value[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_blur_t_value_increment_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_blur_t_value_increment_type[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_time_length[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_time_length[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_start_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_start_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_offset_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_offset_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_t_value[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_t_value[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_colour_t_value_increment_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_colour_t_value_increment_type[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_time_length[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_time_length[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_start_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_start_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_offset_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_offset_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_t_value[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_t_value[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_position_t_value_increment_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_position_t_value_increment_type[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_time_length[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_time_length[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_start_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_start_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_offset_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_offset_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_t_value[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_t_value[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_size_t_value_increment_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_size_t_value_increment_type[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_time_length[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_time_length[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_start_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_start_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_offset_time[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_offset_time[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_justify_offset[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_justify_offset[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_justify_offset[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_justify_offset[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_graphic_offset[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_graphic_offset[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_graphic_offset[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_graphic_offset[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_x_flip_graphic[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_x_flip_graphic[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_y_flip_graphic[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_y_flip_graphic[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_blur_flag[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_blur_flag[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_colour_flag[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_colour_flag[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_position_flag[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_position_flag[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_size_flag[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_size_flag[];
extern SET_UI_OBJECT_SOUND_EFFECT_FUNCTION fn_set_ui_object_sound_effect[];
extern GET_UI_OBJECT_SOUND_EFFECT_FUNCTION fn_get_ui_object_sound_effect[];

/* ui_sys/ui_funcs/ui_flags.c */
extern void set_ui_object_t_value(UI_OBJECT *obj, float t);
extern float get_ui_object_t_value(UI_OBJECT *obj, int time_type);
extern void set_ui_object_t_value_increment_type(UI_OBJECT *obj, int type);
extern int get_ui_object_t_value_increment_type(UI_OBJECT *obj, int time_type);
extern void set_ui_object_time_length(UI_OBJECT *obj, float time_length);

/* ui_sys/ui_funcs/ui_graph.c: the tables */
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_additive_graphic[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_additive_graphic[];
extern SET_UI_OBJECT_GRAPHIC_FUNCTION fn_set_ui_object_texture_graphic[];
extern GET_UI_OBJECT_GRAPHIC_FUNCTION fn_get_ui_object_texture_graphic[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_texture_graphic_enum[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_texture_graphic_enum[];
extern SET_UI_OBJECT_GRAPHIC_FUNCTION fn_set_ui_object_highlighted_texture_graphic[];
extern GET_UI_OBJECT_GRAPHIC_FUNCTION fn_get_ui_object_highlighted_texture_graphic[];
extern SET_UI_OBJECT_GRAPHIC_FUNCTION fn_set_ui_object_selected_texture_graphic[];
extern GET_UI_OBJECT_GRAPHIC_FUNCTION fn_get_ui_object_selected_texture_graphic[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_graphic_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_graphic_type[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_stretch_graphic[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_stretch_graphic[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_start[];

/* ui_sys/ui_funcs/ui_graph.c, ui_obj/basic/ba_size.c */
extern void set_ui_object_graphic_default_functions(void);
extern float get_ui_object_x_size_wrt_state(UI_OBJECT *obj);
extern float get_ui_object_y_size_wrt_state(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_x_size(UI_OBJECT *obj);

/* ui_sys/ui_funcs/ui_size.c: the tables */
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_size_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_size_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_end_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_end_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_end_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_end_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_start_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_start_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_start_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_start_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x_size_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y_size_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_end_highlighted_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_end_highlighted_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_end_highlighted_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_end_highlighted_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_start_highlighted_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_start_highlighted_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_start_highlighted_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_start_highlighted_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x_size_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y_size_start[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_end_selected_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_end_selected_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_end_selected_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_end_selected_y_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_start_selected_x_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_start_selected_x_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_start_selected_y_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_start_selected_y_size[];

/* ui_obj/basic/ba_size.c, ba_pos.c */
extern float raw_get_basic_ui_object_y_size(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_highlighted_x_size(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_highlighted_y_size(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_selected_x_size(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_selected_y_size(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_x(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_y(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_highlighted_x(UI_OBJECT *obj);

/* ui_sys/ui_funcs/ui_txt.c: the tables */
extern SET_UI_OBJECT_TEXT_FUNCTION fn_set_ui_object_text[];
extern GET_UI_OBJECT_TEXT_FUNCTION fn_get_ui_object_text[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_enum[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_enum[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_render_mode[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_render_mode[];
extern SET_UI_OBJECT_TEXT_FUNCTION fn_set_ui_object_add_text[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_justify[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_justify[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_text_rotation[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_text_rotation[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_word_wrap[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_word_wrap[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_tab_width[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_tab_width[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_font_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_font_type[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_font_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_font_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_font_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_font_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_font_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_font_size_start[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_font_colour[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_font_colour_end[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_font_colour_start[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_font_colour[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_font_colour_end[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_font_colour_start[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_highlighted_font_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_highlighted_font_type[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_font_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_font_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_font_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_font_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_font_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_font_size_start[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_font_colour[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_font_colour_end[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_font_colour_start[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_font_colour[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_font_colour_end[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_font_colour_start[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_selected_font_type[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_selected_font_type[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_font_size[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_font_size[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_font_size_end[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_font_size_end[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_font_size_start[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_font_size_start[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_font_colour[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_font_colour_end[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_font_colour_start[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_font_colour[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_font_colour_end[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_font_colour_start[];

/* ui_obj/basic/ba_pos.c */
extern float raw_get_basic_ui_object_highlighted_y(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_selected_x(UI_OBJECT *obj);
extern float raw_get_basic_ui_object_selected_y(UI_OBJECT *obj);

/* ui_sys/ui_funcs/ui_color.c: the tables */
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_end[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_start[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_end[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_start[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_colour[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_colour_end[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_colour_start[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_colour[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_colour_end[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_colour_start[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_colour[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_colour_end[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_colour_start[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_colour[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_colour_end[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_colour_start[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_gradient[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_gradient_end[];
extern SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_gradient_start[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_gradient[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_gradient_end[];
extern GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_gradient_start[];

/* ui_sys/ui_funcs/ui_fns.c */
extern void set_ui_object_function_default_functions(void);

/* ui_sys/ui_funcs/ui_fns.c: the tables */
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_function[];
extern GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_function[];
extern CALL_UI_OBJECT_FUNCTION fn_call_ui_object_function[];
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_draw_function[];
extern GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_draw_function[];
extern CALL_UI_OBJECT_FUNCTION fn_call_ui_object_draw_function[];
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_highlighted_function[];
extern GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_highlighted_function[];
extern CALL_UI_OBJECT_FUNCTION fn_call_ui_object_highlighted_function[];
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_blur_function[];
extern GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_blur_function[];
extern CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_blur_function[];
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_colour_function[];
extern GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_colour_function[];
extern CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_colour_function[];
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_position_function[];
extern GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_position_function[];
extern CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_position_function[];
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_size_function[];
extern GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_size_function[];
extern CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_size_function[];

/* ui_sys/ui_funcs/ui_fns.c, ui_flags.c */
extern void set_ui_object_time_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function);
extern UI_OBJECT_NOTIFY_FUNCTION get_ui_object_time_function(UI_OBJECT *obj);
extern int call_ui_object_time_function(UI_OBJECT *obj, int state);
extern float get_ui_object_time_length(UI_OBJECT *obj, int time_type);
extern void set_ui_object_start_time(UI_OBJECT *obj, float start_time);
extern float get_ui_object_start_time(UI_OBJECT *obj, int time_type);
extern void set_ui_object_offset_time(UI_OBJECT *obj, float offset_time);
extern float get_ui_object_offset_time(UI_OBJECT *obj, int time_type);
extern void set_ui_object_flags_default_functions(void);

/* ui_sys/ui_funcs/ui_notif.c: the tables */
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_notify_on[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_notify_on[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_highlighted_notify_on[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_highlighted_notify_on[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_sound_notify_on[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_sound_notify_on[];

/* ui_sys/ui_funcs/ui_creat.c, ui_draw.c, ui_updt.c: the tables */
extern CREATE_UI_OBJECT_FUNCTION fn_create_ui_object[];
extern UI_OBJECT_FUNCTION fn_destroy_ui_object[];
extern UI_OBJECT_FUNCTION fn_draw_ui_object[];
extern UI_OBJECT_FUNCTION fn_update_ui_object[];

/* general functions */
extern void set_ui_object_size_default_functions(void);
extern void set_ui_object_colour_default_functions(void);
extern void set_ui_object_text_default_functions(void);
extern void set_ui_object_notify_on_default_functions(void);
extern void set_ui_object_update_default_functions(void);

/* ui_obj/area */
extern float get_ui_object_bounded_blur_t_value(UI_OBJECT *obj);
extern float get_ui_object_bounded_colour_t_value(UI_OBJECT *obj);
extern float get_ui_object_bounded_position_t_value(UI_OBJECT *obj);
extern float get_ui_object_bounded_size_t_value(UI_OBJECT *obj);
extern void reset_time_values(UI_OBJECT *obj);
extern void reset_blur_time_values(UI_OBJECT *obj);
extern void reset_colour_time_values(UI_OBJECT *obj);
extern void reset_position_time_values(UI_OBJECT *obj);
extern void reset_size_time_values(UI_OBJECT *obj);
extern UI_OBJECT *search_ui_object_for_last_child(UI_OBJECT *parent);
extern UI_OBJECT *get_nth_child_from_parent(UI_OBJECT *obj, int count);
extern void recursively_autosize_object(UI_OBJECT *obj);
extern void autosize_object(UI_OBJECT *obj);
extern void copy_area_ui_object(UI_OBJECT *obj, AREA_UI_OBJECT *new_area, UI_OBJECT *source, AREA_UI_OBJECT *area);
extern void overload_area_ui_object_create_functions(int type);
extern void overload_area_ui_object_colour_functions(int type);
extern void overload_area_ui_object_draw_functions(int type);
extern void overload_area_ui_object_flag_functions(int type);
extern void overload_area_ui_object_function_functions(int type);
extern void overload_area_ui_object_graphic_functions(int type);
extern void overload_area_ui_object_text_functions(int type);
extern void initialise_area_ui_object_functions(int type);

/* ui_obj/basic */
extern void set_ui_time_stopped(int stopped);
extern float get_ui_delta_time(void);
extern void update_precalculated_values(UI_OBJECT *obj);
extern void recursively_update_precalculated_values(UI_OBJECT *obj);
extern void update_ui_object_sound_effect(UI_OBJECT *obj, int notify);
extern void update_basic_blur_time_value(UI_OBJECT *obj);
extern void update_basic_colour_time_value(UI_OBJECT *obj);
extern void update_basic_position_time_value(UI_OBJECT *obj);
extern void update_basic_size_time_value(UI_OBJECT *obj);
extern void get_ui_object_position_and_size(UI_OBJECT *obj, float *x, float *y, float *x_size, float *y_size);
extern float get_ui_object_start_t_value(UI_OBJECT *obj, int time_type);
extern float get_ui_object_end_t_value(UI_OBJECT *obj, int time_type);
extern void copy_basic_ui_object(UI_OBJECT *obj, BASIC_UI_OBJECT *new_basic, UI_OBJECT *source, BASIC_UI_OBJECT *basic);
extern void move_ui_object_in_parents_list(UI_OBJECT *obj, UI_OBJECT *next);
extern void overload_basic_ui_object_create_functions(int type);
extern void overload_basic_ui_object_draw_functions(int type);
extern void overload_basic_ui_object_flag_functions(int type);
extern void overload_basic_ui_object_function_functions(int type);
extern void overload_basic_ui_object_link_functions(int type);
extern void overload_basic_ui_object_notify_functions(int type);
extern void overload_basic_ui_object_position_functions(int type);
extern void overload_basic_ui_object_size_functions(int type);
extern void overload_basic_ui_object_update_functions(int type);
extern void initialise_basic_ui_object_functions(int type);

/* ui_obj/graphic */
extern void overload_graphic_ui_object_create_functions(int type);
extern void overload_graphic_ui_object_colour_functions(int type);
extern void overload_graphic_ui_object_draw_functions(int type);
extern void overload_graphic_ui_object_flag_functions(int type);
extern void overload_graphic_ui_object_graphic_functions(int type);
extern void initialise_graphic_ui_object_functions(int type);
extern void copy_graphic_ui_object(UI_OBJECT *obj, GRAPHIC_UI_OBJECT *new_graphic, UI_OBJECT *source, GRAPHIC_UI_OBJECT *graphic);

/* ui_obj/screen */
extern char *ui_object_type_strings[];
extern int ui_object_counter;
extern UI_OBJECT *current_screen;
extern void push_ui_screen(UI_OBJECT *this_screen);
extern void pop_ui_screen(int type);
extern UI_OBJECT *get_ui_screen_stack_head(void);
extern UI_OBJECT *get_ui_screen_stack_tail(void);
extern void move_screen_to_stack_head(UI_OBJECT *screen);
extern void copy_screen_ui_object(UI_OBJECT *obj, SCREEN_UI_OBJECT *new_screen, UI_OBJECT *source, SCREEN_UI_OBJECT *screen);
extern void update_ui_screen_stack(void);
extern void overload_screen_ui_object_create_functions(int type);
extern void overload_screen_ui_object_draw_functions(int type);
extern void initialise_screen_ui_object_functions(int type);

/* ui_obj/button */
extern void overload_button_ui_object_create_functions(int type);
extern void overload_button_ui_object_draw_functions(int type);
extern void overload_button_ui_object_link_functions(int type);
extern void initialise_button_ui_object_functions(int type);
extern void copy_button_ui_object(UI_OBJECT *obj, AREA_UI_OBJECT *new_area, UI_OBJECT *source, AREA_UI_OBJECT *area);

/* ui_obj/text */
extern void overload_text_ui_object_create_functions(int type);
extern void overload_text_ui_object_draw_functions(int type);
extern void overload_text_ui_object_flag_functions(int type);
extern void overload_text_ui_object_function_functions(int type);
extern void overload_text_ui_object_text_functions(int type);
extern void initialise_text_ui_object_functions(int type);
extern void copy_text_ui_object(UI_OBJECT *obj, TEXT_UI_OBJECT *new_text, UI_OBJECT *source, TEXT_UI_OBJECT *text);

/* ui_obj/list */
extern void ui_object_list_item_function(UI_OBJECT *obj, int arg);
extern float get_next_list_position(UI_OBJECT *list_object);
extern float get_next_list_virtual_position(UI_OBJECT *list_object);
extern void ui_object_destroy_list_items(UI_OBJECT *list);
extern void simple_add_to_pop_up_list(wchar_t *text, UI_OBJECT *obj);
extern UI_OBJECT *add_to_pop_up_list(wchar_t *text, UI_OBJECT *obj, UI_OBJECT *next_item, int list_id, int font_type, RGB_COLOUR font_colour);
extern int count_number_of_list_items(UI_OBJECT *list);
extern void fit_list_to_items(UI_OBJECT *list);
extern void copy_list_ui_object(UI_OBJECT *obj, LIST_UI_OBJECT *new_list, UI_OBJECT *source, LIST_UI_OBJECT *list);
extern UI_OBJECT *get_list_item(UI_OBJECT *list, int item);
extern void overload_list_ui_object_create_functions(int type);
extern void overload_list_ui_object_draw_functions(int type);
extern void overload_list_ui_object_update_functions(int type);
extern void overload_list_ui_object_flag_functions(int type);
extern void initialise_list_ui_object_functions(int type);

#endif
