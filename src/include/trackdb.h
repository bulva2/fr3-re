/* The loaded track and the functions of trackini.c, trackupt.c and trackutl.c (\modules5\track). Types and names are FR2's,
   offsets are FR3's; known members only. Header name is ours. */
#ifndef TRACKDB_H
#define TRACKDB_H

#include <vector.h>
#include <obj3d.h>
#include <rgb.h>
#include <textlist.h>
#include <trackpt.h>

#define NUMBER_OF_TRACK_ANIMATED_TEXTURES 16
#define TRACK_ANIMATED_TEXTURE_SOURCES 32
#define MAXIMUM_NUMBER_OF_TRACK_TEXTURE_TRANSFORMS 16
#define MAXIMUM_NUMBER_OF_TRACK_OCCLUDERS 32
#define NUMBER_OF_TRACK_OCCLUDER_VIEWS 2

/* names of the first four are FR2's */
typedef enum
{
	TRACK_TEXTURE_TRANSFORM_INVALID,
	TRACK_TEXTURE_TRANSFORM_WATERFALL,
	TRACK_TEXTURE_TRANSFORM_WATER,
	TRACK_TEXTURE_TRANSFORM_CHEVRON_ARROW,
	TRACK_TEXTURE_TRANSFORM_HELICOPTER_ROTOR,
	TRACK_TEXTURE_TRANSFORM_SURF,
	TRACK_TEXTURE_TRANSFORM_WAVES,
	TRACK_TEXTURE_TRANSFORM_WAVES2
} TRACK_TEXTURE_TRANSFORM_TYPES;

typedef enum
{
	TRACK_BOUNDARY_INVALID,
	TRACK_BOUNDARY_DEFAULT,
	TRACK_BOUNDARY_METAL,
	TRACK_BOUNDARY_WOOD,
	TRACK_BOUNDARY_HEDGE,
	TRACK_BOUNDARY_STONE,
	NUM_TRACK_BOUNDARY_TYPES
} TRACK_BOUNDARY_TYPES;

/* how well the cache of ground heights does (trackini.c) */
extern int number_of_track_elevation_checks;
extern int number_of_track_elevation_check_fails;
extern int number_of_track_elevation_cache_hits;
extern int number_of_track_elevation_cache_misses;
extern int maximum_track_elevation_cache_hits;
extern int maximum_track_elevation_cache_misses;
extern float average_track_elevation_cache_hits;
extern float average_track_elevation_cache_misses;

typedef enum
{
	TRACK_OBJECT_TYPE_INVALID,
	TRACK_OBJECT_TYPE_MOVEABLE,
	TRACK_OBJECT_TYPE_DETAIL,
	TRACK_OBJECT_TYPE_NORMAL,
	TRACK_OBJECT_TYPE_4,
	TRACK_OBJECT_TYPE_5
} TRACK_OBJECT_TYPES;

typedef enum
{
	TRACK_ANIMATING_OBJECT_INVALID,
	TRACK_ANIMATING_OBJECT_C130,
	TRACK_ANIMATING_OBJECT_F15,
	TRACK_ANIMATING_OBJECT_HELICOPTER,
	TRACK_ANIMATING_OBJECT_HOVERBOAT,
	TRACK_ANIMATING_OBJECT_LIGHT_AIRCRAFT,
	TRACK_ANIMATING_OBJECT_MARSH_BOAT,
	TRACK_ANIMATING_OBJECT_MONORAIL,
	TRACK_ANIMATING_OBJECT_PLANE_TAKING_OFF,
	TRACK_ANIMATING_OBJECT_TRAIN,
	TRACK_ANIMATING_OBJECT_CAR1,
	TRACK_ANIMATING_OBJECT_CAR2,
	TRACK_ANIMATING_OBJECT_TRUCK1,
	TRACK_ANIMATING_OBJECT_TRUCK2,
	TRACK_ANIMATING_OBJECT_PLANE,
	TRACK_ANIMATING_OBJECT_SCOOTER,
	TRACK_ANIMATING_OBJECT_TRAINCARRIAGE,
	NUMBER_OF_TRACK_ANIMATING_OBJECT_TYPES
} TRACK_ANIMATING_OBJECT_TYPES;

/* an object in the 3D scene */
typedef struct
{
	int data_0;
	object_3d_id_number object;
	char data_8[8];
	VIEWPOINT vp;
	char data_50[0x20];
	unsigned int visible : 1;
	unsigned int inside_out : 1;
	unsigned int lit : 1;
	unsigned int has_shadow : 1;
	unsigned int translucent : 1;
	unsigned int billboard : 1;					/* TRACK_OBJECT_TYPE_4 and the shared objects */
	unsigned int is_shared : 1;
	unsigned int double_sided : 1;					/* TRACK_OBJECT_TYPE_5 */
	unsigned int joints_changed : 1;
	unsigned int data_71_1 : 7;
	unsigned int translucency : 8;
	unsigned int data_73 : 8;
	struct SCENE_LIGHT *light;
	int data_78[3];
	object_3d_id_number **texture_transforms;		/* each at the id and the matrix of a TRACK_TEXTURE_TRANSFORM */
	int joint_instances;
	float height_above_ground;
} TRACK_OBJECT_INSTANCE;

typedef struct TRACK_SECTOR TRACK_SECTOR;

typedef struct TRACK_MOVEABLE_OBJECT
{
	TRACK_OBJECT_INSTANCE *instance;
	int index;
	unsigned int has_parent : 1;
	unsigned int data_8_1 : 7;
	unsigned int parent_index : 8;
	unsigned int number_of_fragments : 8;
	unsigned int data_b : 8;
	OBJECT_3D_ID_BITS id;
	TRACK_SECTOR *sector;
	struct TRACK_MOVEABLE_OBJECT *next;
	struct TRACK_MOVEABLE_OBJECT *prev;
} TRACK_MOVEABLE_OBJECT;

typedef struct
{
	float x;
	float y;
	float z;
	float delta_time;
} TRACK_CAMERA_FLASH;

typedef struct
{
	int number_of_flashes;
	TRACK_CAMERA_FLASH *flashes;
} TRACK_CAMERA_FLASH_LIST;

/* an object that stands in a sector */
typedef struct TRACK_SECTOR_OBJECT
{
	unsigned int essential : 1;						/* drawn even when the details are not */
	unsigned int data_0_1 : 31;
	TRACK_OBJECT_INSTANCE *instance;
	float time;
	float period;
	struct TRACK_SECTOR_OBJECT *next_animated_object;
} TRACK_SECTOR_OBJECT;

/* a triangle of the ground and the light that falls on it */
typedef struct
{
	float x1;
	float z1;
	float x2;
	float z2;
	float x3;
	float z3;
} TRACK_LIGHT_TRIANGLE;

typedef struct
{
	TRACK_LIGHT_TRIANGLE *triangle;
	struct SCENE_LIGHT *light;
} TRACK_LIGHT_AREA;

/* a light in the scenery that has a flare */
typedef struct
{
	float x;
	float y;
	float z;
	float heading;
} TRACK_LIGHT;

struct TRACK_SECTOR
{
	int number_of_objects;
	TRACK_OBJECT_INSTANCE *base_object;
	float radius;
	float occlusion_radius;
	TRACK_CAMERA_FLASH_LIST *camera_flashes;
	void *tyremarks;
	unsigned short number_of_shared_objects;
	unsigned short number_of_light_areas;
	int occlude_objects;
	int number_of_lights;
	TRACK_OBJECT_INSTANCE *reflection_object;
	TRACK_SECTOR_OBJECT *objects;
	TRACK_SECTOR_OBJECT *shared_objects;
	TRACK_MOVEABLE_OBJECT *moveable_objects;
	void *quadtree;
	TRACK_LIGHT_AREA *light_areas;
	TRACK_LIGHT *lights;
};

/* an animated camera that moves an object */
typedef struct
{
	char data_0[0x54];
	object_3d_id_number id;
} TRACK_ANIMATION;

typedef struct
{
	int type;
	TRACK_OBJECT_INSTANCE *instance;
	float t;
	float animation_time;							/* of the object's own animation */
	float animation_period;
	float time_elapsed_since_last_trigger;
	TRACK_ANIMATION *camera;
	int continuous;
	int currently_animating;
	int last_update_in_trigger_area;
} TRACK_ANIMATING_OBJECT;

/* where an object of the scene stands */
typedef struct
{
	object_3d_id_number object;
	OBJECT_3D_ID_BITS sub_object;
	unsigned int single_player : 1;					/* not there in multiplayer races */
	unsigned int essential : 1;
	unsigned int data_8_2 : 30;
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
} TRACK_OBJECT_PLACEMENT;

typedef struct
{
	int number_of_triangles;
	void *triangles;
} TRACK_COVERAGE_MESH;

typedef struct
{
	object_3d_id_number name_id;
	int index;										/* in the database */
} TRACK_SCENE_CAMERA;

/* one scene of the track's database; known members only */
typedef struct
{
	char data_0[8];
	short number_of_placements;
	char data_a[6];
	unsigned char number_of_cameras;
	char data_11[6];
	unsigned char number_of_lights : 6;
	unsigned char data_17_6 : 2;
	char data_18[0x10];
	struct TRACK_SCENE_CAMERA_FLASHES
	{
		int number_of_flashes;
		struct TRACK_SCENE_CAMERA_FLASH
		{
			float x;
			float y;
			float z;
		} *flashes;
	} *camera_flashes;
	TRACK_SCENE_CAMERA *cameras;
	TRACK_OBJECT_PLACEMENT *placements;
	char data_34[4];
	struct SCENE_LIGHT *lights;
} TRACK_OBJECT_3D_SCENE;

/* known members only */
typedef struct
{
	char data_0[0x24];
	struct CAMERA_DATA_STRUCT *cameras;
	TRACK_COVERAGE_MESH *coverage_meshes;
	char data_2c[0x90];
	int number_of_objects;
	char data_c0[0x38];
	void **textures;
} TRACK_OBJECT_3D_DATABASE;

typedef struct
{
	int target_texture_index;
	TRACK_OBJECT_3D_DATABASE *db;
	int number_of_source_textures;
	float delta_time_counter;
	float time_period;
	int current_index;
	int source_texture_indices[TRACK_ANIMATED_TEXTURE_SOURCES];
} TRACK_ANIMATED_TEXTURE;

typedef struct
{
	int type;
	float time;
	object_3d_id_number id;
	VIEWPOINT transform;
} TRACK_TEXTURE_TRANSFORM;

typedef struct
{
	int number_of_transforms;
	TRACK_TEXTURE_TRANSFORM transforms[MAXIMUM_NUMBER_OF_TRACK_TEXTURE_TRANSFORMS];
} TRACK_TEXTURE_TRANSFORM_LIST;

typedef struct
{
	TRACK_BOUNDARY_TYPES type;
	object_3d_id_number id;
} TRACK_BOUNDARY_TYPE;

typedef struct
{
	int number_of_types;
	TRACK_BOUNDARY_TYPE types[NUM_TRACK_BOUNDARY_TYPES];
} TRACK_BOUNDARY_TYPE_LIST;

typedef struct
{
	int number_of_lights;
	TRACK_LIGHT *lights;
	TEXTURE *flare_texture;
} TRACK_LIGHT_LIST;

typedef struct
{
	VECTOR point1;
	VECTOR point2;
	VECTOR normal;
	float normal_dot_point1;
	float radius;
} TRACK_OCCLUDER;

/* an occluder as seen from a viewpoint: the planes through its sides and the viewpoint */
typedef struct
{
	VECTOR normal;
	VECTOR view_normal1;
	VECTOR view_normal2;
	float view_distance;
} TRACK_VISIBLE_OCCLUDER;

typedef struct
{
	int number_of_occluders;
	int number_of_visible_occluders[NUMBER_OF_TRACK_OCCLUDER_VIEWS];
	TRACK_OCCLUDER occluders[MAXIMUM_NUMBER_OF_TRACK_OCCLUDERS];
	TRACK_VISIBLE_OCCLUDER visible_occluders[NUMBER_OF_TRACK_OCCLUDER_VIEWS][MAXIMUM_NUMBER_OF_TRACK_OCCLUDERS];
} TRACK_OCCLUDER_LIST;

typedef struct TRACK_BOUNDARY_LINE TRACK_BOUNDARY_LINE;

typedef struct
{
	char track_name[256];
	int single_player;
	MEMORY_POOL memory_pool;
	MEMORY_POOL database_memory_pool;
	MEMORY_POOL instance_memory_pool;
	TRACK_SECTOR *sectors;
	TRACK_SECTOR ***sector_grid;
	TRACK_OBJECT_INSTANCE **huge_objects;
	void *detail_objects;
	TRACK_MOVEABLE_OBJECT *moveable_objects;
	TRACK_ANIMATING_OBJECT *animating_objects;
	TRACK_SECTOR_OBJECT *animated_objects;			/* the sectors' objects that have an animation of their own */
	TRACK_LIGHT_AREA *light_areas;
	int number_of_sectors;
	int sector_grid_width;
	int sector_grid_height;
	int number_of_huge_objects;
	int number_of_detail_objects;
	int number_of_moveable_objects;
	int number_of_animating_objects;
	float sector_size;
	float sector_position_x;
	float sector_position_z;
	float detail_objects_maximum_view_distance;
	float far_distance;
	void *objects_memory_allocated;
	TRACK_OBJECT_3D_SCENE *base_scene;
	TRACK_OBJECT_3D_SCENE *reflection_scene;
	TRACK_OBJECT_3D_SCENE *objects_scene;
	TRACK_OBJECT_3D_SCENE *animations_scene;
	TRACK_OBJECT_3D_SCENE *light_flares_scene;
	TRACK_OBJECT_3D_SCENE *falling_leaves_scene;
	TEXTURE_LIST *horizon_textures;
	TEXTURE_LIST *track_textures;
	TEXTURE_LIST *track_objects_textures;
	TEXTURE_LIST *mini_horizon_textures;
	TEXTURE_LIST *track_reflection_textures;
	TEXTURE_LIST *track_translucent_textures;
	int number_of_camera_flashes;
	void *camera_flashes_info_array;
	TRACK_CAMERA_FLASH *camera_flashes_array;
	TRACK_PARTICLES particles;
	object_3d_id_number database_id;
	object_3d_id_number horizon_id;
	object_3d_id_number mini_horizon_id;
	object_3d_id_number base_id;
	object_3d_id_number reflection_id;
	object_3d_id_number objects_id;
	object_3d_id_number animations_id;
	object_3d_id_number light_flares_id;
	object_3d_id_number falling_leaves_id;
	object_3d_id_number shadow_texture_id;
	object_3d_id_number headlight_texture_id;
	int sun_flare_type;
	TEXTURE *sun_reflection_flare_texture;
	TEXTURE *reflection_texture;
	RGB_COLOUR light_ambient_colour;
	RGB_COLOUR light_diffuse_colour;
	RGB_COLOUR light_flare_colour;
	RGB_COLOUR light_specular_colour;
	int sun_flare_visible;
	VECTOR sun_position;
	VECTOR light_direction;
	VECTOR light_flare_direction;
	float fog_start;
	float fog_end;
	float car_headlight_strength;
	float wetness;
	float heathaze_strength;
	float snow_density;
	float sun_flare_size;
	RGB_COLOUR fog_colour;
	int pc_full_fog_flag;
	TRACK_ANIMATED_TEXTURE animated_textures[NUMBER_OF_TRACK_ANIMATED_TEXTURES];
} TRACK_3D_DATABASE;

extern char *track_animating_object_type_names[NUMBER_OF_TRACK_ANIMATING_OBJECT_TYPES];
/* a sector that is in view, with the square of its distance */
typedef struct
{
	TRACK_SECTOR *sector;
	float distance;
} VISIBLE_SECTOR;

extern int track_system_track_loaded;
extern int track_textures_preloaded;
extern TRACK_3D_DATABASE track_data;
extern TRACK_OCCLUDER_LIST track_occlusion_info;
extern TRACK_BOUNDARY_TYPE_LIST track_boundary_table;
extern TRACK_TEXTURE_TRANSFORM_LIST track_texture_transforms;
extern TRACK_LIGHT_LIST track_lights;

/* trackini.c */
extern void initialise_track_system(char *base_directory, float far_distance);
extern void initialise_track_particle_effects(char *filename);
extern int get_track_system_track_loaded(void);
extern char *get_track_base_directory(void);
extern void update_track_elevation_statistics(void);
extern TEXTURE_LIST *get_track_translucent_texture_list(void);
extern TRACK_OBJECT_TYPES get_track_object_type(unsigned int type_index);
extern TRACK_ANIMATING_OBJECT_TYPES get_track_animating_object_type_from_name(char *name);
extern int get_track_number_of_moveable_objects(void);
extern TRACK_MOVEABLE_OBJECT *get_track_moveable_objects(void);
extern void initialise_track_boundary_types(void);
extern void initialise_track_texture_transformations(void);
extern TRACK_TEXTURE_TRANSFORM *get_track_texture_transform_from_id(object_3d_id_number id);
extern int get_track_sector_grid_width(void);
extern int get_track_sector_grid_height(void);
extern int get_track_sector_indices_from_position(float x, float z, int *x_index, int *z_index);
extern void get_track_sector_offset_from_position(float x, float z, float *x_offset, float *z_offset);
extern TRACK_SECTOR *get_track_sector_from_position(float x, float z);
extern TRACK_SECTOR *get_track_sector_from_sector_indices(int x_index, int z_index);
extern TRACK_BOUNDARY_LINE *get_track_boundary_lines(float x, float z, int *number_of_lines);
extern object_3d_id_number get_track_database_id(void);
extern object_3d_id_number get_track_base_id(void);
extern object_3d_id_number get_track_objects_id(void);
extern object_3d_id_number get_track_horizon_id(void);
extern object_3d_id_number get_track_mini_horizon_id(void);
extern float get_track_world_x_offset(void);
extern float get_track_world_z_offset(void);
extern float get_track_sector_size(void);
extern float get_track_detail_objects_maximum_view_distance(void);
extern int get_track_number_of_huge_objects(void);
extern TRACK_OBJECT_INSTANCE **get_track_huge_objects(void);
extern int get_track_number_of_animating_objects(void);
extern TRACK_ANIMATING_OBJECT *get_track_animating_objects(void);
extern RGB_COLOUR get_track_fog_colour(void);
extern float get_track_fog_start(void);
extern float get_track_fog_end(void);
extern int get_track_pc_full_fog_flag(void);
extern float get_track_wetness(void);
extern float get_track_heathaze_strength(void);
extern TEXTURE *get_track_sun_reflection_flare_texture(void);
extern VECTOR get_track_sun_position(void);
extern VECTOR get_track_light_direction(void);
extern RGB_COLOUR get_track_light_ambient_colour(void);
extern RGB_COLOUR get_track_light_diffuse_colour(void);
extern TEXTURE *get_track_lights_texture(void);
extern object_3d_id_number get_track_shadow_texture_id(void);
extern object_3d_id_number get_track_headlight_texture_id(void);
extern float get_track_car_headlight_strength(void);
extern int get_track_number_of_occluders(void);
extern TRACK_OCCLUDER *get_track_occluders(void);

/* trackupt.c */
extern void reset_track_moveable_objects(void);
extern void reset_track_moveable_object(TRACK_MOVEABLE_OBJECT *object);
extern void update_track_moveable_object_sector(TRACK_MOVEABLE_OBJECT *object);
extern void update_track_animated_textures(float delta_time);
extern void update_track_animated_objects(int number_of_trigger_positions, VECTOR *positions);
extern void set_track_object_light(TRACK_OBJECT_INSTANCE *instance);

/* trackutl.c */
extern void set_track_light_texture_ids(object_3d_id_number shadow, object_3d_id_number headlight);
extern void set_track_sun_flare_type(int type);
extern TEXTURE *get_track_3d_texture_from_name(char *texture_name);
extern void initialise_track_texture_lists(void);
extern void preload_track_texture_lists(void);
extern int get_track_object_number_of_fragments(object_3d_id_number object);
extern TRACK_OBJECT_PLACEMENT *get_track_object_fragment(object_3d_id_number object, int index);
extern TRACK_BOUNDARY_TYPES get_track_boundary_type(object_3d_id_number *id);
extern void set_track_object_texture_transforms(TRACK_OBJECT_INSTANCE *instance);
extern void insert_track_light_flares(void);
extern struct SCENE_LIGHT *get_track_light_from_position(VECTOR *position);
extern void add_texture_to_track_textures(TEXTURE *texture);
extern void add_texture_to_mini_horizon_textures(TEXTURE *texture);
extern void check_track_unused_objects(void);

#endif
