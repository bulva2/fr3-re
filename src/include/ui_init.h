/* \fr3\source\ui\ui_init.c: the UI's selected object, its events and its colours. Header name is ours. */
#ifndef UI_INIT_H
#define UI_INIT_H

#include <control.h>
#include <rgb.h>
#include <ui_object.h>

extern int ui_allow_back_event_flag;
extern int ui_back_sound_effect;
extern int ui_select_sound_effect; /* 9 for the next selection to sound like an error */
extern char *ui_module_type_names[];

extern RGB_COLOUR ui_black_colour;
extern RGB_COLOUR ui_text_colour;
extern RGB_COLOUR ui_highlighted_text_colour_cycle_to;
extern RGB_COLOUR ui_disabled_colour;
extern RGB_COLOUR ui_red_text_colour;
extern RGB_COLOUR ui_grey_button_text_colour;
extern RGB_COLOUR ui_highlighted_text_colour;

extern void initialise_application_ui_system(void);
extern void deinitialise_application_ui_system(void);
extern void push_ui_events_for_all_players(void);
extern void ui_events_for_all_players(void);
extern void set_player_enum_for_next_push_events_only(int player_enum);
extern void ui_events(void);
extern void ui_select(EVENT *ev);
extern void ui_back(EVENT *ev);
extern void ui_analogue_left_right_function(EVENT *ev);
extern void ui_analogue_up_down_function(EVENT *ev);
extern void set_ui_selected_object(UI_OBJECT *obj);
extern UI_OBJECT *get_ui_selected_object(void);
extern void set_back_event_function_ptr(void (*function_ptr)());
extern int get_race_uninitialised_or_ui_stage(void);
extern int get_race_initialised(void);
extern int get_two_player_front_end_active(void);
extern int get_two_player_ui_module_active(void);

#endif
