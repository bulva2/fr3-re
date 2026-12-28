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
extern void activate_director_secondary_camera(ENTITY *director, ENTITY *camera);
extern void update_director_shake(ENTITY *director, float time);

/* dt_chg.c */
extern ENTITY *get_next_director_camera_in_groups(ENTITY *director, ENTITY *camera, int *groups, int number_of_groups);
extern ENTITY *change_to_look_ahead_camera(ENTITY *director);
extern ENTITY *toggle_reverse_camera(ENTITY *director);
extern ENTITY *change_to_next_player_camera(ENTITY *director);
extern ENTITY *toggle_tv_camera(ENTITY *director);

/* dt_init.c */
extern void initialise_director_active_camera(ENTITY *director, ENTITY *camera, int data);
extern void initialise_director_subject(ENTITY *director);

/* dt_updt.c */
extern void update_director(ENTITY *director, float time);

/* ss_dt.c */
extern void create_end_camera_sequence_events(void);
extern void start_intro_camera_sequences(ENTITY *session);
extern void stop_camera_sequences(ENTITY *session);
extern void pop_session_sequence_events(void);
extern int get_camera_sequence_active(ENTITY *session);
extern ENTITY *get_director_entity(ENTITY *session, int player_index);
extern void set_active_director(ENTITY *session, int player_index, int data);
extern int get_number_of_active_directors(ENTITY *session);
extern int get_session_directors_in_intro(ENTITY *session);

/* not decompiled yet */
extern ENTITY *create_director_entity(int player_index);
extern void update_director_camera_effects(ENTITY *director);
extern void start_director_camera_transition(ENTITY *director);
extern void start_camera_sequence(ENTITY *director, int camera_group, int data, ENTITY *subject, int data2);
extern void end_camera_sequence(ENTITY *director);
extern void update_camera_sequence(ENTITY *director);
extern void update_director_sound_listener(ENTITY *director);
extern void change_director_subject_forwards(ENTITY *director);
extern ENTITY *get_director_player_car(ENTITY *director);
extern void set_director_subject(ENTITY *director, ENTITY *subject);
extern ENTITY *get_director_replay_subject(ENTITY *director);
extern int get_director_subject_finished(ENTITY *director);
extern void set_director_tv_mode(ENTITY *director, int a, int b);
extern void update_director_tv_mode(ENTITY *director);

extern void reinitialise_camera_entity(ENTITY *camera, int a);
extern void initialise_camera_position(ENTITY *camera);
extern void update_camera(ENTITY *camera, float time);
extern void set_camera_viewpoint_render_targets(ENTITY *camera);
extern void set_camera_subject_render_targets(ENTITY *camera);
extern void set_camera_shake_speed(ENTITY *camera, float time);
extern void set_mounting_shake_speed(ENTITY *mounting, float time);

extern void set_controller_vibration(int player_index, int computer);
extern void model_hand_brake_on(CAR_CONTROL *control, int a);
extern void model_hand_brake_off(CAR_CONTROL *control, int a);
extern void clear_car_model_inputs(CAR_CONTROL *control);
extern int get_car_model_automatic_gearbox_enabled(CAR_CONTROL *control);
extern void set_application_render_target_drawable(int player_index, int render_target, int drawable);

#endif
