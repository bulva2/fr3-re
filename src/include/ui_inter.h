/* \fr3\source\ui\ui_inter.c: the game flow's interface to the UI modules (names are FR2's). */

#ifndef UI_INTER_H
#define UI_INTER_H

#include <ui_object.h>
#include <ui_outpt.h>

#define UI_MODULE_STATE_STOPPED 3
#define UI_MODULE_STATE_RUNNING 4

UI_DATA_OUTPUT_STRUCT *get_ui_data_output_ptr(void);
UI_OBJECT *get_ui_module_object_ptr(int type);
void start_ui_module(int type, UI_DATA_OUTPUT_STRUCT *current_ui_data_output_ptr);
void stop_ui_module(int type);
void set_game_flow_ui_module_state(int state);
int get_game_flow_ui_module_state(void);
void reset_ui_object(UI_OBJECT *obj);

#endif
