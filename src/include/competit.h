/* competit.c: the per-driver-profile competition (championship) state. Header name is ours. */
#ifndef COMPETIT_H
#define COMPETIT_H

#include <ent_data.h>

extern void initialise_competition(int driver_profile_index);
extern void set_competition_player_car(DATABASE_CAR *car);
extern DATABASE_CAR *get_competition_player_car(void);
extern void set_competition_player_car_livery(int livery);
extern int get_competition_setup_valid(void);
extern int get_competition_current_stage(void);
extern int competition_has_more_stages(void);
extern void update_competition_results(void);
extern int get_competition_number_of_cars(void);
extern int get_competition_position(int index);
extern int get_competition_stage_position(int index, int stage);
extern int get_competition_points_for_position(int position);
extern void advance_competition_stage(void);
extern void update_competition_stage_positions(void);
extern int get_competition_current_comp_id(void);
extern int get_competition_difficulty_level(void);
extern void update_competition_table(void);
extern void get_competition_table_entry(int *driver, int *points, int position);
extern int get_competition_table_position(int driver);
extern void set_up_competition(void);
extern void set_up_competition_race(void);
extern void add_competition_to_save_list(int driver_profile_index, int slot);
extern void restore_competition_database_pointers(void);
extern int get_competition_driver_car_text_enum(int driver);

#endif
