/* What each type of entity does when it gets a message (the *_msgs.c files), called by en_msgs.c. Header name is ours. */
#ifndef MSGRESP_H
#define MSGRESP_H

extern void overload_camera_message_responses(void);
extern void overload_car_message_responses(void);
extern void overload_driver_message_responses(void);
extern void overload_ghost_message_responses(void);
extern void overload_gameplay_message_responses(void);
extern void overload_mounting_message_responses(void);
extern void overload_world_message_responses(void);
extern void overload_director_message_responses(void);
extern void overload_session_message_responses(void);
extern void overload_bonus_message_responses(void);
extern void overload_team_message_responses(void);
extern void overload_track_message_responses(void);
extern void overload_trigs_message_responses(void);
extern void overload_obstacle_message_responses(void);
extern void overload_update_message_responses(void);

#endif
