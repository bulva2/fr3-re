/* \fr3\source\ui\ui_funcs.c: what the game's screens have in common. */
#ifndef UI_FUNCS_H
#define UI_FUNCS_H

#include <linklist.h>
#include <rgb.h>
#include <ui_object.h>

/* The place of an object's text on the screen. */
typedef struct
{
	float width;
	float height;
	float x;
	float y;
} TEXT_AREA;

extern void initialise_screen(UI_OBJECT *screen, int title, int show_ok_icon, int show_back_icon);
extern void initialise_race_screen(UI_OBJECT *screen, int set_colours, int unused);
extern void initialise_overlay_screen(UI_OBJECT *screen, int unused_1, int unused_2);
extern void initialise_menubar(UI_OBJECT *obj);
extern void set_menubar_icons_drawable(UI_OBJECT *screen, int show_ok_icon, int show_back_icon);
extern void set_menubar_icons_drawable_2(UI_OBJECT *screen, int show_ok_icon, int show_back_icon);
extern void set_xbox_live_icon_drawable(UI_OBJECT *screen, int drawable);
extern void internal_set_button_colours(UI_OBJECT *obj);
extern void move_menubar_to_object(UI_OBJECT *menubar, UI_OBJECT *obj);
extern void set_ui_object_in_sync_with_button(UI_OBJECT *target, UI_OBJECT *button);
extern void reposition_arrows_around_text(UI_OBJECT *text_obj, UI_OBJECT *left_arrow, UI_OBJECT *right_arrow);
extern void reposition_arrows_around_object(UI_OBJECT *obj, UI_OBJECT *left_arrow, UI_OBJECT *right_arrow, int gap);
extern void change_draw_order_to_draw_last(UI_OBJECT *obj);
extern void position_ui_object_centred_on_another_ui_object(UI_OBJECT *move_object, UI_OBJECT *centre_object);
extern void copy_ui_object_size_and_position_with_scale(UI_OBJECT *target_object, UI_OBJECT *source_object,
	float x_scale, float y_scale);
extern void initialise_help_bar_system(UI_OBJECT *screen, int text_enum);
extern void start_screen_select_animation(UI_OBJECT *screen);
extern void start_screen_back_animation(UI_OBJECT *screen, int animate);
extern void set_screen_animation(int active, UI_OBJECT *obj);
extern int get_screen_animation_active(void);
extern UI_OBJECT *get_screen_animation_object(void);
extern void cancel_screen_animation(void);
extern void consume_events(void);
extern void set_screen_direction(UI_OBJECT *obj, int forwards);
extern void selected_button_flash_function(UI_OBJECT *obj, int arg);
extern void menubar_pulse_function(UI_OBJECT *obj, int arg);
extern void screen_left_function(UI_OBJECT *obj, int arg);
extern void screen_animation_finished_function(UI_OBJECT *obj, int arg);
extern void set_screen_animation_callback(void (*function)(void));
extern void *get_screen_animation_callback(void);
extern void move_menubar(UI_OBJECT *screen, UI_OBJECT *obj, int show_arrows, int around_text, int animate);
extern void fit_menubar_around_arrows(UI_OBJECT *screen, UI_OBJECT *obj);
extern void set_draw_area_to_ui_object(UI_OBJECT *obj);
extern void reset_draw_area(void);
extern void reposition_arrows_around_text_area(UI_OBJECT *obj, UI_OBJECT *left_arrow, UI_OBJECT *right_arrow, int animate);
extern void get_ui_object_text_area(UI_OBJECT *obj, TEXT_AREA *area);
extern void get_ui_object_text_size(UI_OBJECT *obj, float *width, float *height);
extern int get_difficulty_level_text(int difficulty_level);
extern void initialise_connection_indicator(UI_OBJECT *obj);
extern void connection_indicator_draw_function(UI_OBJECT *obj, int arg);
extern void set_connection_indicator_ping(UI_OBJECT *obj, int ping);
extern LINKED_LIST_ELEMENT *get_linked_list_element_by_index(LINKED_LIST *linked_list, int index);
extern void add_wrapped_text_to_pop_up_list(wchar_t *text, UI_OBJECT *list, int font_type, RGB_COLOUR font_colour,
	RGB_COLOUR colour);
extern void stack_ui_objects(UI_OBJECT **objects, float *lines);
extern void set_button_font_colours(UI_OBJECT *obj);
extern void set_button_colours(UI_OBJECT *obj);
extern void set_button_disabled(UI_OBJECT *obj, int disabled);
extern void go_to_main_menu(void);
extern void initialise_menubar_icon(UI_OBJECT *screen);
extern void stop_selected_button_flash(UI_OBJECT *selected);

#endif
