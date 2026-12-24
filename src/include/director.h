/* Directors (the cameras' owners) and the session. Header name is ours; start_, stop_ and end_ names, get_director_entity,
   get_director_player_mode and set_active_camera_for_director are FR2's, the others ours. */
#ifndef DIRECTOR_H
#define DIRECTOR_H

#include <ent_data.h>

/* director.c */
extern void activate_director(ENTITY *director);
extern void deactivate_director(ENTITY *director);
extern void start_director_slow_motion(ENTITY *director, float time_length);
extern DIRECTOR_FUNCTION get_director_function(ENTITY *director);
extern void set_director_function(ENTITY *director, DIRECTOR_FUNCTION function);
extern int get_director_default_camera_group(ENTITY *director);
extern DIRECTOR_VIEWPORT *get_director_viewport(ENTITY *director);
extern int get_director_player_mode(ENTITY *director);
extern void set_director_viewport_size(DIRECTOR_VIEWPORT *viewport, int aspect_ratio);
extern void set_active_camera_for_director(ENTITY *director, ENTITY *camera, int instant, int data);
extern void func_4e5ff0(ENTITY *director, ENTITY *camera);
extern void update_director_shake(ENTITY *director, float time);

/* dt_chg.c */
extern ENTITY *func_4e2ed0(ENTITY *director, ENTITY *camera, int *groups, int number_of_groups);
extern ENTITY *func_4e3060(ENTITY *director);
extern ENTITY *func_4e3120(ENTITY *director);
extern ENTITY *func_4e31e0(ENTITY *director);
extern ENTITY *func_4e32b0(ENTITY *director);

/* dt_init.c */
extern void func_4e4310(ENTITY *director, ENTITY *camera, int data);
extern void func_4e43f0(ENTITY *director);

/* dt_updt.c */
extern void update_director(ENTITY *director, float time);

/* ss_dt.c */
extern void func_4eb740(void);
extern void start_intro_camera_sequences(ENTITY *session);
extern void stop_camera_sequences(ENTITY *session);
extern void pop_session_sequence_events(void);
extern int get_camera_sequence_active(ENTITY *session);
extern ENTITY *get_director_entity(ENTITY *session, int player_index);
extern void set_active_director(ENTITY *session, int player_index, int data);
extern int get_number_of_active_directors(ENTITY *session);
extern int func_4ebe30(ENTITY *session);

/* not decompiled yet */
extern ENTITY *create_director_entity(int player_index);
extern void update_director_camera_effects(ENTITY *director);
extern void start_director_camera_transition(ENTITY *director);
extern void start_camera_sequence(ENTITY *director, int camera_group, int data, ENTITY *subject, int data2);
extern void end_camera_sequence(ENTITY *director);
extern void update_camera_sequence(ENTITY *director);
extern void func_4e4c40(ENTITY *director);
extern void func_4e4ce0(ENTITY *director);
extern ENTITY *func_4e4e30(ENTITY *director);
extern void func_4e4ee0(ENTITY *director, ENTITY *subject);
extern ENTITY *func_4e51a0(ENTITY *director);
extern int func_4e5300(ENTITY *director);
extern void set_director_tv_mode(ENTITY *director, int a, int b);
extern void update_director_tv_mode(ENTITY *director);

extern void reinitialise_camera_entity(ENTITY *camera, int a);
extern void initialise_camera_position(ENTITY *camera);
extern void update_camera(ENTITY *camera, float time);
extern void func_4d6020(ENTITY *camera);
extern void func_4d60e0(ENTITY *camera);
extern void func_4d6290(ENTITY *camera, float time);
extern void set_mounting_shake_speed(ENTITY *mounting, float time);

extern void func_4984f0(int player_index, int computer);
extern void model_hand_brake_on(CAR_CONTROL *control, int a);
extern void model_hand_brake_off(CAR_CONTROL *control, int a);
extern void clear_car_model_inputs(CAR_CONTROL *control);
extern int get_car_model_automatic_gearbox_enabled(CAR_CONTROL *control);
extern void set_application_render_target_drawable(int player_index, int render_target, int drawable);

#endif
