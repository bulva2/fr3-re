/* \fr3\source\game\gf_main.c: setting up and clearing away a race, the game flow's state and its setters. Header name is ours. */
#ifndef GF_MAIN_H
#define GF_MAIN_H

extern void initialise_next_race_setup(void);
extern void initialise_race_components(int restart);
extern void deinitialise_race_components(int restart);
extern void deinitialise_game_events(void);
extern void initialise_gameflow(void);
extern void deinitialise_gameflow(void);
extern void prepare_race_setup_for_next_race(void);
extern void set_gameflow_render_set_type_invalid(void);
extern void set_gameflow_new_render_set_type(int type);
extern void update_gameflow_render_set_type(void);
extern void set_gameflow_current_stage(int stage);
extern void set_gameflow_gameflow_type(int gameflow_type);
extern void set_gameflow_previous_gameflow_type(int gameflow_type);
extern void set_gameflow_ford_racing_type(int ford_racing_type);
extern void initialise_gameflow_previous_ui_modules(void);
extern void set_gameflow_current_ui_module(int module_type);
extern void set_gameflow_current_ui_module_to_previous(void);
extern int get_ui_module_already_in_previous_ui_modules(int ui_module);
extern void set_gameflow_current_ui_module_to_previous_instance(int ui_module);
extern void add_gameflow_previous_ui_module(int module_type);
extern void reset_gameflow_previous_ui_modules(void);

#endif
