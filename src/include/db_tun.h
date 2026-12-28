/* \fr3\source\database\db_tun.c: AI and gameplay tuning tables, read from tuning\*. Header name is ours. */
#ifndef DB_TUN_H
#define DB_TUN_H

extern void initialise_tuning_databases(void);
extern void deinitialise_tuning_databases(void);
extern float get_seconds_out_tuning_value(char *name, int car_group, int index);
extern float get_driving_skills_tuning_value(char *name, int car_group, int index);
extern float get_standard_ai_mod_tuning_value(char *name, int car_group, int index);
extern float get_racing_line_ai_mod_tuning_value(char *name, int car_group, int index);
extern float get_drafting_ai_mod_tuning_value(char *name, int car_group, int index);
extern float get_drafting_time_limits_tuning_value(char *name, int car_group, int index);
extern float get_overtake_ai_mod_tuning_value(char *name, int car_group, int index);
extern float get_overtake_time_limits_tuning_value(char *name, int car_group, int index);
extern float get_overtake_start_spacing_tuning_value(char *name, int car_group, int index);
extern float get_overtake_inrace_spacing_tuning_value(char *name, int car_group, int index);
extern float get_overtake_opponents_limits_tuning_value(char *name, int car_group, int index);

#endif
