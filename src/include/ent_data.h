/* The data of each entity type (ENTITY.data), as far as it is known: the ends of the lists. Sizes are the original ones, from
   entity_type_database. Header and struct names are ours, member names after the list types. */
#ifndef ENT_DATA_H
#define ENT_DATA_H

#include <entity.h>
#include <vector.h>
#include <linklist.h>

typedef struct
{
	LIST_LINK update_link;
} MOBILE_ENTITY;

typedef struct
{
	LIST_LINK bonus_link;
	LIST_LINK update_link;
	int bonus_type;
	unsigned char active : 1;
	unsigned char collected : 1;
	float offset;							/* across the track */
	float interpolant;
	char data_28[0x4];
	VIEWPOINT viewpoint;
	VECTOR scale;
	int object_id;
	void *object;
	struct DATABASE_BODY *body;
} BONUS_ENTITY;

/* How a camera or a mounting shakes: its offset moves towards a random target, which changes once a period. */
typedef struct
{
	float period;
	float time;
	float amplitude;
	float speed;
	float speed_scale;
	unsigned int enabled : 1;
	VECTOR target;
	VECTOR offset;
} CAMERA_SHAKE;

/* Where the picture sits in the director's viewport; the first two are filled in from the other four. */
typedef struct
{
	float height;
	float width;
	float x1;
	float y1;
	float x2;
	float y2;
} CAMERA_VIEWPORT;

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	char data_10[0x4];
	VIEWPOINT viewpoint;
	VECTOR velocity;
	char data_64[0x18];
	LIST_ROOT camera_mounting_root;
	LIST_LINK director_camera_active_link;
	LIST_LINK director_camera_history_link;
	LIST_LINK director_camera_link;
	int level;
	int group;
	int secondary_group;
	void *free_look;
	CAMERA_SHAKE *shake;
	int data_bc;
	int initialise_base_attributes;
	int initialise_specific_attributes;
	int data_c8;
	int subject_visible;
	float time_length;
	float current_time;
	float coverage_start;
	float coverage_stop;
	unsigned char coverage_start_moved : 1;
	unsigned char coverage_start_set : 1;
	unsigned char coverage_stop_set : 1;
	float *transition;
	int *focus_timer;
	float *blend;
	float *xyz_control;
	CAMERA_VIEWPORT viewport;
	float field_of_view;
	struct CAMERA_DATA_STRUCT *camera_data;
	VECTOR focus;
	VECTOR offset;
	char name[0x20];
	float data_154;
	float data_158;
	float data_15c;
	float data_160;
	struct									/* RGB_COLOUR; including rgb.h here changes the code of ob_updt.c */
	{
		unsigned char b;
		unsigned char g;
		unsigned char r;
		unsigned char a;
	} data_164, data_168, data_16c;
	unsigned char data_170 : 1;
} CAMERA_ENTITY;

typedef struct CAR_CONTROL_STRUCT
{
	signed char *physics;					/* a RIGID_BODY, which starts with its number */
	unsigned char data_4_0 : 7;
	unsigned char gear_up : 1;
	char data_5[0x8];
	unsigned char quantized_accelerator_position;
	unsigned char quantized_brake_position;
	char data_f[0x2];
	unsigned char gear;
	unsigned char clutch_disabled;
	signed char quantized_steering_position;
	char data_14[0x24];
	float hand_brake_position;
	char data_3c[0x38];
	float boost;
	char data_78[0x6c];
	float speed;
	float slip_streaming_effect;
} CAR_CONTROL;

/* The parts of one wheel in a car's 3D object: lists of its sub objects. */
typedef struct
{
	unsigned char number_of_hubs;
	unsigned char number_of_wheels;
	unsigned char number_of_suspensions;
	unsigned char number_of_supports;
	void *hubs;
	void *wheels;
	void *suspensions;
	void *moving_wheels;
	void *static_wheels;
	void *supports;
} WHEEL_OBJECT_LISTS;

typedef struct CAR_DATA_208_STRUCT
{
	char data_0[0x44];
	int text_enum;
	char data_48[0x4];
	int token_text_enum;
	char data_50[0x104];
	int car_group_type;
	int time_car_group_type;
	char data_15c[0x38];
	void *body;
} CAR_DATA_208;

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	short physics_id;
	short current_vertex;
	VIEWPOINT viewpoint;
	VECTOR velocity;
	float total_interpolant;
	float interpolant;
	float previous_total_interpolant;
	float previous_interpolant;
	float translucency;
	struct CAR_PHYSICS_STRUCT *physics;
	int data_7c;
	unsigned int visibility_flags;
	int data_84;
	LIST_ROOT ghost_root;
	LIST_LINK director_active_subject_link;
	LIST_LINK director_subject_history_link;
	LIST_LINK session_car_link;
	LIST_LINK car_link;
	struct CAR_CONTROL_STRUCT *car_model;
	void *instance;
	int object_id;
	void (*update_function)(ENTITY *car);
	int machine_id;
	float speed;
	float max_speed;
	float engine_rpm;
	float brake_input;
	float maximum_deceleration;
	float wheel_heading;
	float catchup_factor;
	float data_f0;
	float catchup_biasing;
	float steering_input;
	float accelerator_input;
	float offset;							/* across the track */
	float racing_line_offset;
	float max_tyre_lateral_acc;
	float previous_offset;
	float last_trigger_interpolant;
	char data_114[0x8];
	int control_type;
	float network_time;						/* since the last update from the car's own machine */
	float network_time_length;				/* between the last two */
	float network_silence_time;				/* the car is taken out after two seconds */
	char network_data[0x2c];				/* what the car's machine sends, CAR_NETWORK_DATA in cr_creat.c */
	char network_control[0x20];				/* NETWORK_CONTROL in cr_creat.c */
	VECTOR network_rotation;				/* quaternions: the target and where the car was */
	VECTOR network_start_rotation;
	VECTOR network_position_error;
	VECTOR network_position_correction;
	unsigned short player_name[16];			/* wchar_t */
	unsigned char position;
	unsigned char number_of_boosts;
	unsigned char number_of_laps;
	int team_index;
	float race_time;
	float boost_time;
	float best_lap_time;
	float lap_time;
	float last_lap_time;
	int finished_flag;
	int behaviour_type;
	ENTITY *next_trigger;
	float boost_desire;
	float catchup_value;
	struct CAR_DATA_208_STRUCT *car_data;
	unsigned char spoiler_depth;			/* the numbers of sub objects in the lists at the end */
	unsigned char data_20d;
	unsigned char brake_lights_on_depth;
	unsigned char brake_lights_off_depth;
	unsigned char brake_lights_on;
	unsigned char reverse_lights_on_depth;
	unsigned char reverse_lights_off_depth;
	unsigned char left_exhaust_flash_depth[4];
	unsigned char right_exhaust_flash_depth[4];
	int number_of_flares;
	float super_start_strength;
	float brake_light_strength;
	char data_228[0x4];
	float player_translucency[2];
	char data_234[0x8];
	float mounting_translucency[2];						/* a translucency for each player too */
	char data_244[0x8];
	float network_translucency[2];
	char data_254[0x8];
	void *exhausts[5];
	struct CAR_LIGHT_STRUCT *headlights;
	struct CAR_LIGHT_STRUCT *rear_lights;
	struct CAR_LIGHT_STRUCT *brake_lights;
	void *boost_sound;
	void *wheel_effects;
	WHEEL_OBJECT_LISTS wheel_objects[4];
	void *flares[5];
	void *left_boost_emitter;
	void *right_boost_emitter;
	void *boost_particle_emitter;
	void *exhaust_particle_emitter;
	void *spoilers;
	void *brake_lights_on_list;
	void *brake_lights_off_list;
	void *reverse_lights_on_list;
	void *reverse_lights_off_list;
	void *left_exhaust_flash[4];
	void *right_exhaust_flash[4];
} CAR_ENTITY;

/* A director's part of the screen: the size, as a share of the area given by the two corners. */
typedef struct
{
	float height;
	float width;
	float x1;
	float y1;
	float x2;
	float y2;
} DIRECTOR_VIEWPORT;

typedef struct
{
	float time;
	float time_length;
	int active;
} DIRECTOR_TIMER;

/* Called once by a director's next update. */
typedef ENTITY *(*DIRECTOR_FUNCTION)(ENTITY *director);

typedef struct
{
	LIST_ROOT director_active_subject_root;
	LIST_ROOT director_camera_active_root;
	LIST_ROOT director_camera_history_root;
	LIST_ROOT director_camera_root;
	LIST_ROOT director_subject_history_root;
	LIST_LINK director_link;
	LIST_LINK update_link;
	char data_40[0x4];
	int depth_of_field;
	int heat_haze;
	int motion_blur;
	float motion_blur_value;
	DIRECTOR_TIMER *player_out_timer;
	int camera_sequence_id;
	int return_camera_group_id;
	int return_subject;
	int camera_sequence_index;
	int camera_sequence_length;
	int camera_sequence_active;
	int camera_sequence_loop;
	struct SOUND_LISTENER_STRUCT *listener;
	unsigned char reverb_active : 1;
	char data_79[0x3];
	float slow_motion_time;
	float slow_motion_time_length;
	int slow_motion_active;
	float subject_time;
	char data_8c[0x8];
	float look_ahead_distance;
	char data_98[0xc];
	float camera_stiffness;
	float camera_damping;
	int behaviour_interest[15];
	int number_of_tug_of_war_cameras;
	int tv_camera_chosen;
	int tv_choose_camera;
	int tv_choose_subject;
	DIRECTOR_VIEWPORT (*viewports[3])[2][2];
	int player_index;
	int active;
	int data_10c;
	int locked;
	DIRECTOR_FUNCTION function;
} DIRECTOR_ENTITY;

typedef struct
{
	LIST_ROOT car_root;
	LIST_LINK driver_link;
	LIST_LINK update_link;
	float reverse_time;
	char data_24[0x4];
	int player_index;
	int participant_index;
	int competition_points;
	int handbrake_latch;
	int chosen_gap;
	int previous_chosen_gap;
} DRIVER_ENTITY;

typedef struct
{
	LIST_LINK gameplay_link;
	LIST_LINK update_link;
	char data_18[0x348];
	void *gameplay_ai_function_ptr;
	char data_364[0x4];
} GAMEPLAY_ENTITY;

#define NUMBER_OF_GHOST_WHEELS 4
#define NUMBER_OF_GHOST_KEYS 500

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	char data_10[0x4];
	VIEWPOINT viewpoint;
	char data_54[0x34];
	LIST_LINK director_active_subject_link;
	char data_94[0xc];
	LIST_LINK ghost_link;
	char *object;
	WHEEL_OBJECT_LISTS wheel_objects[NUMBER_OF_GHOST_WHEELS];
	int playback_active;
	int playback_valid;
	int record_index;
	int number_of_playback_keys;
	int playback_index;
	float best_lap_time;
	float lap_time;
	float playback_timer;
	float record_timer;
	float lap_interpolant;
	float next_record_time;
	VECTOR spline[4];	/* two positions, then their tangents */
	VIEWPOINT next_viewpoint;
	VIEWPOINT playback_viewpoint;
	VECTOR record_position[NUMBER_OF_GHOST_KEYS];
	VECTOR record_rotation[NUMBER_OF_GHOST_KEYS];	/* quaternions */
	float record_time[NUMBER_OF_GHOST_KEYS];
	VECTOR playback_position[NUMBER_OF_GHOST_KEYS];
	VECTOR playback_rotation[NUMBER_OF_GHOST_KEYS];
	float playback_time[NUMBER_OF_GHOST_KEYS];
	unsigned char brake_lights_on_depth;		/* the numbers of sub objects in the lists below */
	unsigned char brake_lights_off_depth;
	unsigned char reverse_lights_on_depth;
	unsigned char reverse_lights_off_depth;
	unsigned char left_exhaust_flash_depth[4];
	unsigned char right_exhaust_flash_depth[4];
	void *brake_lights_on_list;
	void *brake_lights_off_list;
	void *reverse_lights_on_list;
	void *reverse_lights_off_list;
	void *left_exhaust_flash[4];
	void *right_exhaust_flash[4];
} GHOST_ENTITY;

typedef struct
{
	int type;
	int bind_x;
	int bind_y;
	int bind_z;
} MOUNTING_SUBJECT_BINDING;

/* How much a mounting's offset is scaled for one subject (a car, by its name). */
typedef struct
{
	char name[0x20];
	float scale;
} MOUNTING_SUBJECT_SCALE;

typedef struct
{
	char data_0[0xc];
	int sub_type;
	char data_10[0x4];
	VIEWPOINT viewpoint;
	VECTOR velocity;
	float total_interpolant;
	float interpolant;
	char data_6c[0x1c];
	LIST_LINK camera_mounting_link;
	LIST_LINK mounting_link;
	float scale;
	int number_of_subject_scales;
	MOUNTING_SUBJECT_BINDING *subject_binding;
	float *follow;
	float *transition;
	float *track_move;
	void *free_move;
	CAMERA_SHAKE *shake;
	float *blend;
	float *swing;
	MOUNTING_SUBJECT_SCALE *subject_scales;
	VECTOR offset;
} MOUNTING_ENTITY;

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	short physics_id;
	short current_vertex;
	VIEWPOINT viewpoint;
	VECTOR velocity;
	float total_interpolant;
	float interpolant;
	char data_6c[0xc];
	int physics_object;
	LIST_ROOT fragment_root;
	LIST_LINK fragment_link;
	LIST_LINK obstacle_link;
	LIST_LINK obstacle_gameplay_link;
	unsigned char active : 1;
	unsigned char resettable : 1;
	unsigned char collided : 1;
	unsigned char visible : 1;
	char data_a9[0x3];
	float update_timer;
	float offset;
	float nearest_sqr_range;
	float start_interpolant;
	VECTOR scale;							/* of its body: x, y, z and average */
	VECTOR start_position;
	VIEWPOINT start_viewpoint;
	int object_shape;
	char *object;
	struct DATABASE_BODY *body;
	struct DATABASE_MATERIAL_STRUCT *material;
	struct TRACK_OBJECT_STRUCT *track_object;	/* NULL if a script placed it */
} OBSTACLE_ENTITY;

typedef struct
{
	LIST_ROOT obstacle_root;
	char data_8[0xc];
} SECTOR_ENTITY;

#define NUMBER_OF_SESSION_PLAYER_CARS 2
#define NUMBER_OF_DIFFICULTY_LEVELS 4
#define NUMBER_OF_DIFFICULTY_VALUES 18

typedef struct
{
	LIST_ROOT director_root;
	LIST_ROOT session_car_root;
	LIST_ROOT session_sound_effect_root;
	LIST_ROOT session_team_root;
	LIST_ROOT track_root;
	LIST_LINK session_link;
	LIST_LINK update_link;
	char data_40[0x4];
	int data_valid_flag;
	int number_of_directors;
	int number_of_players;
	int ingame_paused_flag;
	int racing_line_visible_flag;
	int data_58;
	int data_5c;
	unsigned char race_started : 1;
	unsigned char data_60_1 : 1;
	char data_61[0x3];
	float speed_limit;
	int data_68;
	float ai_tuning_value;
	int data_70;
	int data_74;
	float race_timer;
	int difficulty_level;
	float difficulty[NUMBER_OF_DIFFICULTY_LEVELS][NUMBER_OF_DIFFICULTY_VALUES];	/* from gamedata */
	char data_1a0[0x4];
	float catchup_leader_power_adjustment;
	float catchup_loser_power_adjustment;
	float catchup_min_range;
	float catchup_max_range;
	ENTITY *player_cars[NUMBER_OF_SESSION_PLAYER_CARS];
} SESSION_ENTITY;

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	char data_10[0x6c];
	LIST_LINK session_sound_effect_link;
	int data_88;
	LINKED_LIST *sound_list;
} SOUND_EFFECT_ENTITY;

typedef struct
{
	LIST_ROOT driver_root;
	LIST_LINK team_link;
	LIST_LINK session_team_link;
	LIST_LINK update_link;
	char data_2c[0x4];
} TEAM_ENTITY;

typedef struct
{
	LIST_ROOT trigs_root;
	LIST_ROOT bonus_root;
	LIST_ROOT mounting_root;
	LIST_ROOT obstacle_gameplay_root;
	LIST_LINK track_link;
	LIST_LINK update_link;
	char data_38[0x8];
} TRACK_ENTITY;

typedef struct
{
	LIST_LINK trigs_link;
	LIST_LINK update_link;
	char data_18[0x4];
	float offset;
	float radius;
	float radius_squared;
	float interpolant;
	VECTOR position;
	int trigs_type;
	ENTITY *left_cone;
	ENTITY *right_cone;
} TRIGS_ENTITY;

typedef struct
{
	LIST_ROOT update_root;
	LIST_LINK update_link;
	int sub_type;
} UPDATE_ENTITY;

typedef struct
{
	LIST_ROOT team_root;
	LIST_ROOT update_root;
	LIST_ROOT session_root;
	LIST_ROOT gameplay_root;
	int driver_rating_score[7];
	int difficulty_level_points[4];
} WORLD_ENTITY;

#endif
