/* ss_dt.c: the session's directors and the camera sequences. Header name is ours. */
#ifndef SS_DT_H
#define SS_DT_H

#include <control.h>
#include <entity.h>
#include <vector.h>

extern void create_session_directors(ENTITY *session);
extern int get_session_depth_of_field_allowed(ENTITY *session);
extern int get_session_heat_haze_allowed(ENTITY *session);
extern int get_session_motion_blur_allowed(ENTITY *session);
extern void initialise_session_directors(ENTITY *session);
extern int get_car_is_active_subject(ENTITY *session, ENTITY *subject);
extern void start_outro_camera_sequences(ENTITY *session);
extern int get_number_of_directors_with_finished_subject(ENTITY *session);
extern void reverse_camera_event(EVENT *event);
extern void change_camera_event(EVENT *event);
extern void change_subject_event(EVENT *event);
extern void activate_next_session_director(void);
extern void set_session_directors_tv_mode(ENTITY *session, int a, int b);
extern void get_director_camera_positions(ENTITY *session, VECTOR **positions, int number);

#endif
