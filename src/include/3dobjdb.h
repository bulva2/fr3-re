/* \modules5\3d\3dobjdb.c: the databases of 3d objects, as they lie in memory. Type and member names are FR2's; header name is ours. The files
   that only read the databases describe the parts they use themselves. */
#ifndef OBJECT_3D_DATABASE_H
#define OBJECT_3D_DATABASE_H

#include <memalloc.h>
#include <matrix.h>

typedef int object_3d_id_number;

typedef enum
{
	OBJECT_3D_ID_TYPE_INVALID,
	OBJECT_3D_ID_TYPE_DATABASE,
	OBJECT_3D_ID_TYPE_SCENE,
	OBJECT_3D_ID_TYPE_GEOMETRY,
	OBJECT_3D_ID_TYPE_TEXTURE,
	OBJECT_3D_ID_TYPE_SUB_OBJECT,
	OBJECT_3D_ID_TYPE_CAMERA,
	OBJECT_3D_ID_TYPE_LIVERY,
	OBJECT_3D_ID_TYPE_LIGHT,
	OBJECT_3D_ID_TYPE_TEXTURE_TRANSFORM,
	OBJECT_3D_ID_TYPE_SCENE_LINK_TYPE,
	OBJECT_3D_ID_TYPE_BOUNDARY_TYPE,
	OBJECT_3D_ID_TYPE_JOINT,
	OBJECT_3D_ID_TYPE_LOCATOR,
	OBJECT_3D_ID_TYPE_SKELETAL_ANIMATION
} OBJECT_3D_ID_TYPES;

typedef struct
{
	unsigned int database_id : 8;
	unsigned int database_index : 4;
	unsigned int type : 4;
	unsigned int index : 16;
} OBJECT_3D_ID_BITS;

#define ID_DATABASE_ID(id) ((*(OBJECT_3D_ID_BITS *)&(id)).database_id)
#define ID_DATABASE_INDEX(id) ((*(OBJECT_3D_ID_BITS *)&(id)).database_index)
#define ID_TYPE(id) ((*(OBJECT_3D_ID_BITS *)&(id)).type)
#define ID_INDEX(id) ((*(OBJECT_3D_ID_BITS *)&(id)).index)

typedef struct
{
	float x;
	float y;
	float z;
} OBJECT_3D_POINT;

/* the optional parts of the header follow */
typedef struct
{
	struct
	{
		unsigned short additive : 1;
		unsigned short translucent : 1;
		unsigned short luminous : 1;
		unsigned short specular : 1;
		unsigned short reflective : 1;
		unsigned short same_as_last_surface : 1;
		unsigned short shadow_mapped : 1;
		unsigned short dark_mapped : 1;
		unsigned short texture_transform : 1;
		unsigned short receives_projected_shadows : 1;
		unsigned short double_sided_safe : 1;
		unsigned short skinned_surface : 1;
	} flags;
	unsigned short texture_index;
	unsigned short number_of_points;
	unsigned short number_of_strips;
	unsigned short first_vertex;
	unsigned short number_of_vertices;
	unsigned short first_index;
	unsigned short number_of_indices;
} OBJECT_3D_SURFACE;

typedef struct
{
	unsigned short number_of_surfaces;
	struct
	{
		unsigned short coloured_vertices : 1;
		unsigned short has_reflective_surfaces : 1;
		unsigned short has_specular_surfaces : 1;
		unsigned short has_shadow_surfaces : 1;
		unsigned short has_dark_surfaces : 1;
		unsigned short shadow_geometry : 1;
		unsigned short sectorized : 1;
		unsigned short world_coordinates : 1;
		unsigned short skinned_geometry : 1;
	} flags;
	unsigned short *indices;			/* strips: a count and that many points */
	OBJECT_3D_SURFACE *surfaces;
	char *points_data;
} OBJECT_3D_SURFACE_INFORMATION;

typedef struct
{
	float radius;
	float unknown_4[3];
	float bounding_box[6];
	OBJECT_3D_SURFACE_INFORMATION opaque;
	OBJECT_3D_SURFACE_INFORMATION translucent;
	void *vertex_buffer;
	void *index_buffer;
	float x_offset;
	float z_offset;
} OBJECT_3D;

/* which part of a scene has a name; a name can be used more than once */
typedef struct
{
	unsigned short sub_object_index;
	unsigned short object_index;
} OBJECT_3D_SUB_OBJECT_INDEX;

typedef struct
{
	object_3d_id_number camera_name_id;
	int camera_index;
} OBJECT_3D_SCENE_CAMERA_INFO;

/* a curve as Maya's animation code keeps it (3dcamera.c) */
typedef struct
{
	unsigned int is_step : 1;
	unsigned int is_weighted : 1;
	unsigned int is_linear : 1;
	float fX1;
	float fX4;
	float fCoeff[4];
	float fPolyY[4];
} ANIMATION_CURVE;

/* the file has a keyframe's tangents, the game needs the curve from it to the next keyframe */
typedef struct
{
	float time;
	float value;
	union
	{
		struct
		{
			float tan_in_x;
			float tan_in_y;
			float tan_out_x;
			float tan_out_y;
		} tangents;
		ANIMATION_CURVE curve;
	} data;
} OBJECT_3D_ANIMATION_KEYFRAME;

typedef struct
{
	unsigned short number_of_keyframes;
	unsigned short current_keyframe;
	unsigned short weighted_tangents;
	unsigned short type;
	OBJECT_3D_ANIMATION_KEYFRAME *keyframes;
} OBJECT_3D_ANIMATION_CHANNEL;

typedef struct
{
	int number_of_channels;
	OBJECT_3D_ANIMATION_CHANNEL *channels;
} OBJECT_3D_ANIMATION;

typedef struct
{
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
	float viewangle;
	int camera_position_control;
	int camera_orientation_control;
	int camera_zoom_control;
	int camera_framing;
	float camera_pan_lag_time;
	float camera_zoom_reaction_time;
	float camera_zoom_lag_time;
	float camera_max_zoom_speed;
	float camera_min_view_angle;
	float camera_max_view_angle;
	int camera_focus_pull;
	int camera_tracking_aim;
	int camera_shake;
	int camera_wobble;
	object_3d_id_number coverage_mesh_id;
	int unknown_58;
	float animation_timelength;
	OBJECT_3D_ANIMATION *animation;
	char *camera_text;
} OBJECT_3D_SCENE_CAMERA;

typedef struct
{
	float x0;
	float z0;
	float x1;
	float z1;
	float x2;
	float z2;
} OBJECT_3D_COVERAGE_TRIANGLE;

typedef struct
{
	int number_of_triangles;
	OBJECT_3D_COVERAGE_TRIANGLE *triangles;
} OBJECT_3D_COVERAGE_MESH;

typedef struct
{
	object_3d_id_number scene_id;
	object_3d_id_number type_id;
	unsigned int flags;
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
} OBJECT_3D_SCENE_LINK_OBJECT;

typedef struct
{
	VECTOR position;
	VECTOR direction;
	VECTOR centre;
	VECTOR diffuse;
	VECTOR ambient;
	float squared_radius;
	int light_name_index;
	int coverage_mesh_index;
} OBJECT_3D_SCENE_LIGHT;

typedef struct OBJECT_3D_SCENE_JOINT
{
	union
	{
		struct
		{
			unsigned int animated : 1;
			unsigned int rotation_order : 4;
		} flags;
		unsigned int value;
	} flags;
	int scene_joint_index;
	object_3d_id_number joint_name_id;
	int number_of_children;
	union
	{
		int index;						/* in the file */
		OBJECT_3D_ANIMATION *ptr;
	} animation;
	VIEWPOINT bind_pose;
	VECTOR orientation[3];
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
	struct OBJECT_3D_SCENE_JOINT *children;
} OBJECT_3D_SCENE_JOINT;

typedef struct
{
	object_3d_id_number id;
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
} OBJECT_3D_SCENE_LOCATOR;

/* a skeletal animation of a scene, and the scene that has it */
typedef struct
{
	object_3d_id_number animation_id;
	object_3d_id_number scene_id;
} OBJECT_3D_SCENE_SKELETAL_ANIMATION;

typedef struct
{
	object_3d_id_number type_id;
	float x;
	float z;
	float x_direction;
	float z_direction;
	float length;
	float reciprocal_length;
} OBJECT_3D_LINE_SEGMENT;

typedef struct
{
	int number_of_lines;
	OBJECT_3D_LINE_SEGMENT *lines;
} OBJECT_3D_LINE_SEGMENTS_INFO;

typedef struct
{
	float x;
	float y;
	float z;
} OBJECT_3D_SCENE_CAMERA_FLASH;

typedef struct
{
	int number_of_flashes;
	OBJECT_3D_SCENE_CAMERA_FLASH *flashes;
} OBJECT_3D_SCENE_CAMERA_FLASH_INFO;

/* a part of a scene */
typedef struct OBJECT_3D_DATABASE_ENTRY
{
	object_3d_id_number geometry_id;
	unsigned char number_of_sub_objects;
	unsigned char number_of_sub_object_indices : 6;
	unsigned char default_visibility : 1;
	unsigned char collision_contribution : 1;
	unsigned char is_static_sub_object : 1;
	unsigned char unknown_6_1 : 7;
	unsigned char is_sprite : 1;
	unsigned char padding : 7;
	OBJECT_3D_SUB_OBJECT_INDEX *sub_object_indices;
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
	struct OBJECT_3D_DATABASE_ENTRY *parent;
	struct OBJECT_3D_DATABASE_ENTRY *sub_objects;
} OBJECT_3D_DATABASE_ENTRY;

typedef struct
{
	object_3d_id_number geometry_id;
	short shadow_polygon_object_index;
	short collision_object_index;
	short number_of_scene_link_objects;
	short total_number_of_sub_objects;
	short total_number_of_joints;
	unsigned char number_of_texture_liveries;
	unsigned char number_of_texture_transformations;
	unsigned char number_of_cameras;
	unsigned char number_of_sub_objects;
	unsigned char number_of_lod_thresholds;
	unsigned char number_of_joints;
	unsigned char number_of_sub_object_indices;
	unsigned char number_of_sub_object_table_entries;
	unsigned char total_number_of_sub_object_indices;
	unsigned char number_of_scene_lights : 6;
	unsigned char has_line_segments : 1;
	unsigned char is_simple_object : 1;
	unsigned char number_of_locators;
	unsigned char number_of_skeletal_animations;
	int *texture_liveries;
	object_3d_id_number *texture_transformation_ids;
	OBJECT_3D_LINE_SEGMENTS_INFO *segments;
	OBJECT_3D_SCENE_CAMERA_FLASH_INFO *camera_flashes;
	OBJECT_3D_SCENE_CAMERA_INFO *cameras;
	OBJECT_3D_SCENE_LINK_OBJECT *scene_link_objects;
	void *sub_object_indices_table;
	OBJECT_3D_SCENE_LIGHT *scene_lights;
	OBJECT_3D_SCENE_JOINT *scene_joints;
	OBJECT_3D_SCENE_LOCATOR *scene_locators;
	OBJECT_3D_SCENE_SKELETAL_ANIMATION *skeletal_animations;
	float radius;
	float last_approximation_distance;
	float *lod_thresholds;
	OBJECT_3D_SUB_OBJECT_INDEX *sub_object_indices;
	union
	{
		OBJECT_3D_DATABASE_ENTRY *sub_objects;
		object_3d_id_number *geometry_ids;
	} hierarchy;
} OBJECT_3D_SCENE_DATABASE_ENTRY;

typedef struct
{
	int in_use;
	int database_counter;
	int loaded;
	int unload;								/* once loaded; its owner didn't want to wait */
	MEMORY_POOL pool;
	int unknown_14;
	char *geometry_raw_data;
	OBJECT_3D_SCENE_DATABASE_ENTRY *scenes;
	OBJECT_3D *geometry;
	OBJECT_3D_SCENE_CAMERA *cameras_array;
	OBJECT_3D_COVERAGE_MESH *coverage_meshes;
	OBJECT_3D_SCENE_LINK_OBJECT *scene_link_array;
	OBJECT_3D_SCENE_LIGHT *scene_light_array;
	OBJECT_3D_LINE_SEGMENTS_INFO *scene_line_segment_headers_array;
	OBJECT_3D_LINE_SEGMENT *scene_line_segments_array;
	OBJECT_3D_SCENE_JOINT *scene_joint_array;
	OBJECT_3D_SCENE_LOCATOR *scene_locator_array;
	OBJECT_3D_SCENE_SKELETAL_ANIMATION *scene_skeletal_animation_array;
	OBJECT_3D_ANIMATION *scene_animations_array;
	OBJECT_3D_ANIMATION_CHANNEL *scene_animation_channels_array;
	OBJECT_3D_ANIMATION_KEYFRAME *scene_animation_keyframes_array;
	OBJECT_3D_SCENE_CAMERA_FLASH *camera_flash_array;
	OBJECT_3D_SCENE_CAMERA_FLASH_INFO *camera_flash_headers_array;
	OBJECT_3D_SCENE_CAMERA_INFO *camera_info_array;
	OBJECT_3D_DATABASE_ENTRY *scene_sub_objects_array;
	OBJECT_3D_SUB_OBJECT_INDEX *scene_sub_object_indices_array;
	object_3d_id_number *scene_simple_sub_object_array;
	char *sub_object_quick_search_memory;
	float *scene_approximations_array;
	int *scene_texture_liveries_array;
	int total_number_of_raw_3d_objects;
	OBJECT_3D_SURFACE *object_database_surfaces;
	unsigned short *object_database_surface_indices;
	char *object_database_surface_points;
	char *information_database;
	char **enumeration_names;
	char **sub_object_names;
	char **livery_names;
	char **texture_transform_names;
	char **scene_link_type_names;
	char **camera_names;
	char **light_names;
	char **boundary_type_names;
	char **joint_names;
	char **locator_names;
	char **skeletal_animation_names;
	char *camera_text_ptr;
	int number_of_scene_names;
	int number_of_sub_object_names;
	int number_of_livery_names;
	int number_of_texture_transform_names;
	int number_of_scene_link_type_names;
	int number_of_camera_names;
	int number_of_light_names;
	int number_of_boundary_type_names;
	int number_of_joint_names;
	int number_of_locator_names;
	int number_of_skeletal_animation_names;
	int number_of_coverage_meshes;
	int number_of_system_texture_palettes;
	int number_of_system_textures;
	int unknown_f4;
	void **system_textures;
	int unknown_fc;
	void *system_texture_info;
	void **system_texture_palettes;
	char **system_texture_names;
	void *system_texture_name_hashes;
	void **system_texture_name_hash_table;
	object_3d_id_number *texture_transformation_id_array;
} OBJECT_3D_DATABASE_INFO;

#endif
