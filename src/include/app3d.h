/* The 3D side of the game: the render targets of each player (\fr3\source\app3d\rendtarg.c). Header name is ours; the names are
   FR2's. */
#ifndef APP3D_H
#define APP3D_H

#include <vector.h>

#define MAX_PLAYERS 2
#define MAX_APPLICATION_CAR_OBJECTS 32

enum APPLICATION_RENDER_TARGETS
{
	RENDER_TARGET_MAIN,
	RENDER_TARGET_MIRROR,
	RENDER_TARGET_ENVMAP,
	NUM_APPLICATION_RENDER_TARGETS
};

/* Which way round the view angle is worked out from the shape of the view. */
enum VIEW_ANGLE_MODES
{
	VIEW_ANGLE_MODE_WIDTH,
	VIEW_ANGLE_MODE_4_3,
	VIEW_ANGLE_MODE_HEIGHT
};

#ifndef FLOAT_COLOUR_DEFINED
#define FLOAT_COLOUR_DEFINED
typedef struct
{
	float r;
	float g;
	float b;
	float a;
} FLOAT_COLOUR;
#endif

/* The light that falls on a place on the track; known members only, original size. */
typedef struct
{
	int unknown_0[4];
	VECTOR direction;
	int unknown_20[4];
	FLOAT_COLOUR colour;
	FLOAT_COLOUR ambient;
	int unknown_50[3];
} SCENE_LIGHT;

/* A 3D object in the world; known members only. */
typedef struct
{
	int unknown_0;
	int id;
	int unknown_8;
	float approximation_distance;
	VIEWPOINT vp;
	int unknown_50[2];
	float distance;
	int unknown_5c[5];
	unsigned int visible : 1;
	unsigned int inside_out : 1;
	unsigned int lit : 1;
	unsigned int has_shadow : 1;
	unsigned int translucent : 1;
	unsigned int unknown_70_5 : 4;
	unsigned int shadowed : 1;
	unsigned int shadow_texture : 6;
	unsigned int translucency : 8;
	unsigned int unknown_70_24 : 8;
	SCENE_LIGHT *light;
} INSTANCE_3D;

/* What drawing a car needs, one for each car of the race. */
typedef struct
{
	INSTANCE_3D *inst3d;
	int shadow_bounding_box;
	struct ENTITY *en;
	SCENE_LIGHT previous_light;
	SCENE_LIGHT next_light;
	SCENE_LIGHT light;
	SCENE_LIGHT *track_light;
	int visible;
	int shadow_index;
	float light_blend;
	float phase;
	float translucency[MAX_PLAYERS];
} CAR_3D_STATE;

extern CAR_3D_STATE application_car_objects[MAX_APPLICATION_CAR_OBJECTS];
extern VIEWPOINT vis_vp;

/* A car in one of the views. */
typedef struct VIEW_CAR_STRUCT
{
	INSTANCE_3D *inst3d;
	CAR_3D_STATE *state;
	struct VIEW_CAR_STRUCT *prev;
	struct VIEW_CAR_STRUCT *next;
} VIEW_CAR;

typedef struct APPLICATION_RENDER_SETTINGS_STRUCT
{
	int valid;
	int render_type;
	int player_index;
	void *texture;
	float viewport_x1;
	float viewport_y1;
	float viewport_x2;
	float viewport_y2;
	void *render_list;
	void *flare_list;
	VIEW_CAR view_cars[32];
	int shadow_textures[4];
	VIEW_CAR *first_car;
	int sector_scan_radius;
	int visible_sector_offset;
	int number_of_visible_sectors;
	float width_view_angle;
	float height_view_angle;
	float distance_factor;
	struct ENTITY *camera_en;
	VIEWPOINT vp;
	VIEWPOINT *target_vp;
	int drawable;
	int view_angle_mode;
	float x1;
	float y1;
	float x2;
	float y2;
	float view_angle;
	float aspect_width;
	float aspect_height;
} APPLICATION_RENDER_SETTINGS;

typedef struct
{
	int type;
	int allow_external_access;
	int default_drawable;
	int max_count;
} RENDER_TARGET_DATABASE_TYPE;

extern const RENDER_TARGET_DATABASE_TYPE render_target_database[NUM_APPLICATION_RENDER_TARGETS];
extern float draw_distance;
extern int application_visual_range;

extern void initialise_application_sector_scan_table(void);
extern void set_environment_map_render_target(int player_index, int render_target, VIEWPOINT *vp, VIEWPOINT *target_vp, float x1,
	float y1, float x2, float y2, float width_view_angle, float height_view_angle, float distance_factor);
extern void reset_application_render_targets(void);
extern void create_application_render_target(int player_index, int render_target);
extern void destroy_application_render_target(int player_index, int render_target);
extern int get_application_main_render_target_count(void);
extern VECTOR *get_render_target_scan_origin(APPLICATION_RENDER_SETTINGS *render_info);
extern void update_application_render_target_view_angles(APPLICATION_RENDER_SETTINGS *render_info);
extern void update_application_render_targets(void);
extern void update_environment_map_render_targets(void);
extern void set_application_render_target_drawable(int player_index, int render_target, int drawable);
extern void set_application_render_target_viewpoint(int player_index, int render_target, VIEWPOINT *vp);
extern void set_application_render_target_subject_viewpoint(int player_index, int render_target, VIEWPOINT *vp);
extern void set_application_render_target_camera_entity(int player_index, int render_target, void *camera_en);
extern void set_application_render_target_draw_area(int player_index, int render_target, float x1, float y1, float x2, float y2);
extern void set_application_render_target_view_angle(int player_index, int render_target, float view_angle, int view_angle_mode);
extern void set_application_render_target_aspect(int player_index, int render_target, float width, float height);
extern float get_application_render_target_width_view_angle(int player_index, int render_target);
extern float get_application_render_target_height_view_angle(int player_index, int render_target);
extern int get_application_render_target_valid(int player_index, int render_target);

extern APPLICATION_RENDER_SETTINGS application_render_setting_table[MAX_PLAYERS][NUM_APPLICATION_RENDER_TARGETS];

/* app3d.c */
extern void initialise_application_3d_system(void);
extern void deinitialise_application_3d_system(void);
extern void update_application_dynamic_objects(float delta_time);
extern void initialise_application_effects(void);
extern void deinitialise_application_effects(void);
extern void insert_car_object_into_application(struct ENTITY *en, INSTANCE_3D *instance, int cockpit_instance);
extern void insert_misc_object_into_application(INSTANCE_3D *instance);
extern void set_application_car_objects_translucency(int player_index);
extern void assign_car_shadow_textures(APPLICATION_RENDER_SETTINGS *render_info);
extern void update_render_target_system(void);
extern void draw_application_create_car_lists(void);
extern void process_shadows(void);
extern void set_application_3d_environment_settings(APPLICATION_RENDER_SETTINGS *render_info, int viewcone_approx);
extern void scan_misc_object_sectors(APPLICATION_RENDER_SETTINGS *render_info);
extern void set_application_car_object_translucency_value(struct ENTITY *en, int player_index, float translucency);

#endif
