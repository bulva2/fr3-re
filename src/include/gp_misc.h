/* \fr3\source\entity\gameplay\gp_misc.c: what the game types share. */
#ifndef GP_MISC_H
#define GP_MISC_H

#include <wchar.h>
#include <entity.h>

extern int gameplay_count_cars(void);
extern ENTITY *gameplay_get_player(int player_id);
extern int gameplay_get_car_player_id(ENTITY *car_en);
extern void gameplay_set_cars_number_of_boosts(int value);
extern int gameplay_sort_by_position(const void *e1, const void *e2);
extern float gameplay_get_difference_in_normalised_interpolant(float interpolant_one, float interpolant_two);
extern void gameplay_set_best_lap(float *last_lap, float *best_lap);
extern void gameplay_set_winner(ENTITY *winner);
extern void gameplay_make_car_invisible(void *ptr);
extern void gameplay_activate_car(ENTITY *car_en, int fade, float translucency);
extern void gameplay_deactivate_car(ENTITY *car_en, float fade_duration);
extern void gameplay_park_car(void *ptr);
extern void gameplay_display_time_difference(float time, float target_time);
extern void gameplay_display_range(wchar_t *text, int size, ENTITY *player, ENTITY *opponent, float track_length);
extern int gameplay_lap(ENTITY *car_en, int number_of_laps);
extern ENTITY *gameplay_course(ENTITY *car_en, int number_of_laps);
extern void gameplay_reset_smashable_obstacles(void);
extern void gameplay_reset_bonuses(void);
extern void gameplay_park_all_ai_cars(void);
extern ENTITY *gameplay_setup_next_car(ENTITY *player, int participant_id, float target_initial_lead, unsigned char fade);
extern void gameplay_rolling_reset(ENTITY *target, ENTITY *car_en, float total_interpolant, float interpolant, float offset, float speed);
extern void gameplay_set_results(ENTITY *winner, int number_of_players);
extern void gameplay_set_player_results(int player, int won, int position, float best_lap_time);
extern void gameplay_update_best_lap(ENTITY *car_en);

#endif
