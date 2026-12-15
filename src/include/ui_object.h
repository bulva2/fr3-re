/* \modules5\ui: the UI objects (areas, texts, buttons, lists, screens). Header name is ours; types, tables and functions
   are FR2's unless named by address. */
#ifndef UI_OBJECT_H
#define UI_OBJECT_H

#define NUM_UI_TYPES 8

typedef struct UI_OBJECT
{
	int type;
	void *data;
} UI_OBJECT;

/* Every type's data starts with a BASIC_UI_OBJECT. Only its links are known so far. */
typedef struct BASIC_UI_OBJECT
{
	char unknown_00[0x90];
	UI_OBJECT *association;
	UI_OBJECT *parent;
	UI_OBJECT *child;
	UI_OBJECT *next;
	UI_OBJECT *prev;
} BASIC_UI_OBJECT;

/* Per-type function tables, indexed by the object's type: ui_sys/ui_funcs/ fills them with defaults, then each type's
   overload_X_ui_object_Y_functions puts in its own. */
typedef void (*UI_OBJECT_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_LINK_FUNCTION)(UI_OBJECT *obj, UI_OBJECT *obj2);
typedef UI_OBJECT *(*GET_UI_OBJECT_LINK_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_INT_FUNCTION)(UI_OBJECT *obj, int value);
typedef int (*GET_UI_OBJECT_INT_FUNCTION)(UI_OBJECT *obj);
typedef void (*SET_UI_OBJECT_FLOAT_FUNCTION)(UI_OBJECT *obj, float value);
typedef float (*GET_UI_OBJECT_FLOAT_FUNCTION)(UI_OBJECT *obj);

/* ui_sys/ui_funcs/ui_draw.c */
extern UI_OBJECT_FUNCTION fn_draw_ui_object[];
/* ui_sys/ui_funcs/ui_flags.c */
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_justify_offset[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_justify_offset[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_justify_offset[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_justify_offset[];
extern SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_list_box_y_space[];
extern GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_list_box_y_space[];

/* ui_sys/ui_funcs/ui_links.c; their place in this header decides the layout of the tables there */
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
/* ui_obj/basic */
extern void overload_basic_ui_object_create_functions(int type);
extern void overload_basic_ui_object_draw_functions(int type);
extern void overload_basic_ui_object_flag_functions(int type);
extern void overload_basic_ui_object_function_functions(int type);
extern void initialise_basic_ui_object_functions(int type);
extern void overload_basic_ui_object_link_functions(int type);
extern void overload_basic_ui_object_notify_functions(int type);
extern void overload_basic_ui_object_position_functions(int type);
extern void overload_basic_ui_object_size_functions(int type);
extern void overload_basic_ui_object_update_functions(int type);
/* ui_obj/area */
extern void func_482c00(UI_OBJECT *obj, void *new_data, int unused, void *old_data);
extern void overload_area_ui_object_create_functions(int type);
extern void overload_area_ui_object_colour_functions(int type);
extern void overload_area_ui_object_draw_functions(int type);
extern void overload_area_ui_object_flag_functions(int type);
extern void overload_area_ui_object_function_functions(int type);
extern void initialise_area_ui_object_functions(int type);
extern void overload_area_ui_object_graphic_functions(int type);
extern void overload_area_ui_object_text_functions(int type);
/* ui_obj/graphic */
extern void overload_graphic_ui_object_create_functions(int type);
extern void overload_graphic_ui_object_colour_functions(int type);
extern void overload_graphic_ui_object_draw_functions(int type);
extern void overload_graphic_ui_object_flag_functions(int type);
extern void overload_graphic_ui_object_graphic_functions(int type);
/* ui_obj/screen */
extern void overload_screen_ui_object_create_functions(int type);
/* ui_obj/button */
extern void overload_button_ui_object_create_functions(int type);
extern void overload_button_ui_object_draw_functions(int type);
extern void overload_button_ui_object_link_functions(int type);
/* ui_obj/text */
extern void overload_text_ui_object_create_functions(int type);
extern void overload_text_ui_object_draw_functions(int type);
extern void overload_text_ui_object_flag_functions(int type);
extern void overload_text_ui_object_function_functions(int type);
extern void overload_text_ui_object_text_functions(int type);
/* ui_obj/list */
extern void overload_list_ui_object_create_functions(int type);
extern void overload_list_ui_object_draw_functions(int type);
extern void overload_list_ui_object_update_functions(int type);
extern void overload_list_ui_object_flag_functions(int type);

#endif
