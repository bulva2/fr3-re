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
	unsigned char data_1c_0 : 1;
	unsigned char data_1c_1 : 1;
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
	float data_c;
	float data_10;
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
	int data_a8;
	int data_ac;
	int data_b0;
	void *data_b4;
	CAMERA_SHAKE *shake;
	int data_bc;
	int data_c0;
	int data_c4;
	int data_c8;
	int subject_visible;
	float data_d0;
	float data_d4;
	float coverage_start;
	float coverage_stop;
	unsigned char coverage_start_moved : 1;
	unsigned char coverage_start_set : 1;
	unsigned char coverage_stop_set : 1;
	float *data_e4;
	int *data_e8;
	float *data_ec;
	float *data_f0;
	CAMERA_VIEWPORT viewport;
	float field_of_view;
	struct CAMERA_DATA_STRUCT *camera_data;
	VECTOR data_114;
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
	char data_0[0x4];
	unsigned char data_4_0 : 7;
	unsigned char data_4_7 : 1;
	char data_5[0xc];
	unsigned char data_11;
	unsigned char data_12;
	char data_13[0x25];
	float data_38;
	char data_3c[0x38];
	float boost;
	char data_78[0x6c];
	float data_e4;
	float data_e8;
} CAR_CONTROL;

typedef struct CAR_DATA_208_STRUCT
{
	char data_0[0x44];
	int data_44;
	char data_48[0x4];
	int data_4c;
	char data_50[0x104];
	int data_154;
	int data_158;
	char data_15c[0x38];
	void *data_194;
} CAR_DATA_208;

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	short data_10;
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
	struct CAR_CONTROL_STRUCT *data_c0;
	void *instance;
	int object_id;
	void (*update_function)(ENTITY *car);
	int machine_id;
	float speed;
	float data_d8;
	char data_dc[0x4];
	float data_e0;
	float maximum_deceleration;
	char data_e8[0xc];
	float data_f4;
	char data_f8[0x4];
	int data_fc;
	float offset;							/* across the track */
	float racing_line_offset;
	float data_108;
	float previous_offset;
	float last_trigger_interpolant;
	char data_114[0x8];
	int control_type;
	float network_time;						/* since the last update from the car's own machine */
	float network_time_length;				/* between the last two */
	int data_128;
	char network_data[0x2c];				/* what the car's machine sends, CAR_NETWORK_DATA in cr_creat.c */
	char network_control[0x20];				/* NETWORK_CONTROL in cr_creat.c */
	VECTOR network_rotation;				/* quaternions: the target and where the car was */
	VECTOR network_start_rotation;
	VECTOR network_position_error;
	VECTOR network_position_correction;
	char data_1b8[0x20];
	unsigned char position;
	unsigned char data_1d9;
	unsigned char number_of_laps;
	char data_1db[0x5];
	float race_time;
	float boost_time;
	float best_lap_time;
	float lap_time;
	float last_lap_time;
	int data_1f4;
	int data_1f8;
	ENTITY *next_trigger;
	char data_200[0x4];
	float catchup_value;
	struct CAR_DATA_208_STRUCT *data_208;
	unsigned char data_20c[7];
	unsigned char data_213[4];
	unsigned char data_217[4];
	char data_21b;
	int number_of_flares;
	float data_220;
	float brake_light_strength;
	char data_228[0x4];
	float player_translucency[2];
	char data_234[0x8];
	float data_23c[2];						/* a translucency for each player too */
	char data_244[0x8];
	float data_24c[2];
	char data_254[0x8];
	void *exhausts[5];
	struct CAR_LIGHT_STRUCT *headlights;
	struct CAR_LIGHT_STRUCT *rear_lights;
	struct CAR_LIGHT_STRUCT *brake_lights;
	void *boost_sound;
	void *wheel_effects;
	struct
	{
		int data_0;
		void *data_4;
		void *data_8;
		void *data_c;
		void *data_10;
		void *data_14;
		void *data_18;
	} data_284[4];
	void *flares[5];
	void *data_308;
	void *data_30c;
	void *data_310;
	void *data_314;
	void *data_318;
	void *data_31c;
	void *data_320;
	void *data_324;
	void *data_328;
	void *data_32c[4];
	void *data_33c[4];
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
	int data_44;
	int data_48;
	int data_4c;
	float data_50;
	DIRECTOR_TIMER *data_54;
	int data_58;
	int data_5c;
	int data_60;
	int data_64;
	int data_68;
	int camera_sequence_active;
	int camera_sequence_loop;
	struct SOUND_LISTENER_STRUCT *listener;
	unsigned char reverb_active : 1;
	char data_79[0x3];
	float slow_motion_time;
	float slow_motion_time_length;
	int slow_motion_active;
	float data_88;
	char data_8c[0x8];
	float data_94;
	char data_98[0xc];
	float data_a4;
	float data_a8;
	int data_ac[15];
	int data_e8;
	int data_ec;
	int data_f0;
	int data_f4;
	DIRECTOR_VIEWPORT (*viewports[3])[2][2];
	int player_index;
	int active;
	int data_10c;
	int data_110;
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
	int data_2c;
	int data_30;
	int data_34;
	int data_38;
	int data_3c;
} DRIVER_ENTITY;

typedef struct
{
	LIST_LINK gameplay_link;
	LIST_LINK update_link;
	char data_18[0x348];
	void *gameplay_ai_function_ptr;
	char data_364[0x4];
} GAMEPLAY_ENTITY;

/* The recording of one ghost car: allocated arrays, contents unknown yet. */
typedef struct
{
	int unknown;
	void *data_0;
	void *data_4;
	void *data_8;
	void *data_c;
	void *data_10;
	void *data_14;
} GHOST_RECORD;

#define NUMBER_OF_GHOST_RECORDS 4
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
	GHOST_RECORD records[NUMBER_OF_GHOST_RECORDS];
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
	char data_8eac[0x4];
	unsigned char data_8eb0[4];					/* one per exhaust, left */
	unsigned char data_8eb4[4];					/* right */
	void *data_8eb8;
	void *data_8ebc;
	void *data_8ec0;
	void *data_8ec4;
	void *data_8ec8[4];
	void *data_8ed8[4];
} GHOST_ENTITY;

typedef struct
{
	int type;
	int data_4;
	int data_8;
	int data_c;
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
	float *data_ac;
	float *data_b0;
	float *data_b4;
	void *data_b8;
	CAMERA_SHAKE *shake;
	float *data_c0;
	float *data_c4;
	MOUNTING_SUBJECT_SCALE *subject_scales;
	VECTOR offset;
} MOUNTING_ENTITY;

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	short data_10;
	short data_12;
	VIEWPOINT viewpoint;
	VECTOR velocity;
	float total_interpolant;
	float interpolant;
	char data_6c[0xc];
	int data_78;
	LIST_ROOT fragment_root;
	LIST_LINK fragment_link;
	LIST_LINK obstacle_link;
	LIST_LINK obstacle_gameplay_link;
	unsigned char data_a8_0 : 1;
	unsigned char resettable : 1;
	unsigned char data_a8_2 : 1;
	unsigned char visible : 1;
	char data_a9[0x3];
	float update_timer;
	float offset;
	float data_b4;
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
	int data_44;
	int data_48;
	int number_of_players;
	int data_50;
	int data_54;
	int data_58;
	int data_5c;
	unsigned char race_started : 1;
	unsigned char data_60_1 : 1;
	char data_61[0x3];
	float data_64;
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
