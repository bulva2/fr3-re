/* \fr3\source\game\gf_manag.c: the game flow manager. Header name is ours. */
#ifndef GF_MANAG_H
#define GF_MANAG_H

extern void gameflow_manager(void);
extern void update_gameflow_current_stage(int stage, int ui_module, int ui_module_move_type);
extern void set_next_ui_module(int ui_module);
extern void set_goal_selection(int level);
extern void exit_race_to_frontend(void);
extern void start_save(void);

#endif
