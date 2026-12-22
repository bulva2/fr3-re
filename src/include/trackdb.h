/* The loaded track (\modules5\track\trackini.c, not decompiled yet) and the functions of trackupt.c. Types and names are FR2's,
   offsets are FR3's; known members only. Header name is ours. */
#ifndef TRACKDB_H
#define TRACKDB_H

#include <vector.h>
#include <obj3d.h>

#define NUMBER_OF_TRACK_ANIMATED_TEXTURES 16
#define TRACK_ANIMATED_TEXTURE_SOURCES 32
#define MAXIMUM_NUMBER_OF_TRACK_TEXTURE_TRANSFORMS 16

/* names of the first four are FR2's */
typedef enum
{
	TRACK_TEXTURE_TRANSFORM_INVALID,
	TRACK_TEXTURE_TRANSFORM_WATERFALL,
	TRACK_TEXTURE_TRANSFORM_WATER,
	TRACK_TEXTURE_TRANSFORM_CHEVRON_ARROW,
	TRACK_TEXTURE_TRANSFORM_HELICOPTER_ROTOR,
	TRACK_TEXTURE_TRANSFORM_5,
	TRACK_TEXTURE_TRANSFORM_6,
	TRACK_TEXTURE_TRANSFORM_7
} TRACK_TEXTURE_TRANSFORM_TYPES;

/* an object in the 3D scene */
typedef struct
{
	int data_0;
	object_3d_id_number object;
	char data_8[8];
	VIEWPOINT vp;
	char data_50[0x20];
	unsigned int visible : 1;
	unsigned int data_70_1 : 1;
	unsigned int lit : 1;
	unsigned int data_70_3 : 5;
	unsigned int data_71_0 : 1;
	unsigned int data_71_1 : 23;
	struct SCENE_LIGHT *light;
} TRACK_OBJECT_INSTANCE;

typedef struct TRACK_SECTOR TRACK_SECTOR;

typedef struct TRACK_MOVEABLE_OBJECT
{
	TRACK_OBJECT_INSTANCE *instance;
	int index;
	unsigned int has_parent : 1;
	unsigned int data_8_1 : 7;
	unsigned int parent_index : 8;
	unsigned int data_a : 16;
	int data_c;
	TRACK_SECTOR *sector;
	struct TRACK_MOVEABLE_OBJECT *next;
	struct TRACK_MOVEABLE_OBJECT *prev;
} TRACK_MOVEABLE_OBJECT;

struct TRACK_SECTOR
{
	char data_0[0x30];
	TRACK_MOVEABLE_OBJECT *moveable_objects;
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
	float data_c;
	float data_10;
	float time_elapsed_since_last_trigger;
	TRACK_ANIMATION *camera;
	int continuous;
	int currently_animating;
	int last_update_in_trigger_area;
} TRACK_ANIMATING_OBJECT;

typedef struct TRACK_TIMED_OBJECT
{
	int data_0;
	TRACK_OBJECT_INSTANCE *instance;
	float time;
	float period;
	struct TRACK_TIMED_OBJECT *next;
} TRACK_TIMED_OBJECT;

typedef struct
{
	float x;
	float y;
	float z;
	float delta_time;
} TRACK_CAMERA_FLASH;

/* where an object of the scene stands */
typedef struct
{
	object_3d_id_number object;
	char data_4[8];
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
	char data_0[0x28];
	TRACK_COVERAGE_MESH *coverage_meshes;
	int data_2c;
	TRACK_OBJECT_PLACEMENT *placements;
	char data_34[0xc4];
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
	char track_name[256];
	char data_100[0x14];
	TRACK_SECTOR **sector_grid;
	char data_118[8];
	TRACK_MOVEABLE_OBJECT *moveable_objects;
	TRACK_ANIMATING_OBJECT *animating_objects;
	TRACK_TIMED_OBJECT *timed_objects;
	char data_12c[0x18];
	int number_of_moveable_objects;
	int number_of_animating_objects;
	char data_14c[0x20];
	TRACK_OBJECT_3D_DATABASE *objects_scene;
	char data_170[0x24];
	int number_of_camera_flashes;
	void *camera_flashes_info_array;
	TRACK_CAMERA_FLASH *camera_flashes_array;
	char data_1a0[0x14];
	object_3d_id_number animations_id;
	char data_1b8[0x10];
	object_3d_id_number lights_id;
	char data_1cc[0x88];
	TRACK_ANIMATED_TEXTURE animated_textures[NUMBER_OF_TRACK_ANIMATED_TEXTURES];
} TRACK_3D_DATABASE;

extern int track_system_track_loaded;
extern TRACK_3D_DATABASE track_3d_database;
extern int track_number_of_texture_transformations;
extern TRACK_TEXTURE_TRANSFORM track_texture_transforms[MAXIMUM_NUMBER_OF_TRACK_TEXTURE_TRANSFORMS];

extern void reset_track_moveable_objects(void);
extern void reset_track_moveable_object(TRACK_MOVEABLE_OBJECT *object);
extern void update_track_moveable_object_sector(TRACK_MOVEABLE_OBJECT *object);
extern void update_track_animated_textures(float delta_time);
extern void update_track_animated_objects(int number_of_trigger_positions, VECTOR *positions);
extern void set_track_object_light(TRACK_OBJECT_INSTANCE *instance);

#endif
