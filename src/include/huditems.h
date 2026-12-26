/* \fr3\source\overlay\huditems.c: the panels, bars and messages of the head-up display. Header and names are ours. */
#ifndef HUDITEMS_H
#define HUDITEMS_H

#include <stddef.h>
#include <entity.h>
#include <hud.h>

extern void set_hud_items_layout(HUD_LAYOUT *layout);
extern void hud_draw_position(int text, int position, int number_of_cars, int highlight);
extern void hud_draw_cars_left(int text, int number_of_cars);
extern void hud_draw_lap(int text, int lap, int number_of_laps);
extern void hud_draw_lap_times(float lap_time, float last_lap_time, float best_lap_time);
extern void hud_draw_boosts(float time, float maximum_time, int number_of_boosts, int new_boosts);
extern void hud_draw_boosting(float time, float maximum_time, float flash, int boosting_type);
extern void hud_draw_position_text(wchar_t *text);
extern void hud_draw_drafting_power(float value, float maximum_value);
extern void hud_draw_time_remaining(int text, float time, int highlight);
extern void hud_draw_bonus_time(float time);
extern void hud_draw_laps_left(int lap, int number_of_laps);
extern void hud_draw_target_car(int text);
extern void hud_draw_target_time(float time);
extern void hud_draw_combo(int number_of_cars);
extern void hud_draw_clip_text(int text);
extern void hud_draw_player_finished(int player, int position);
extern void hud_show_elimination_cars_left(ENTITY **cars, int number_of_cars);
extern void hud_show_elimination_cars_right(ENTITY **cars, int number_of_cars);
extern void hud_show_duel_cars(ENTITY **cars, int number_of_cars);
extern void hud_show_duel_opponents(ENTITY **cars, int number_of_cars);
extern void hud_show_countdown(void);
extern void hud_show_bonus(wchar_t *text, void (*function)(void));
extern void hud_show_overtake_bonus_time(void);
extern void hud_show_driving_skills_bonus_time(void);
extern void hud_show_message(wchar_t *text);
extern void hud_show_two_messages(wchar_t *text1, wchar_t *text2);

#endif
