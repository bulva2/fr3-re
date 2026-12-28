/* A 3D object in the world: which scene of which database, where it is and how it's drawn (3dconstr.c makes them). Struct and member names
   are FR2's, except for the parts that are new in FR3. Header name is ours. */
#ifndef INST3D_H
#define INST3D_H

#include <vector.h>

typedef int object_3d_id_number;					/* obj3d.h */

/* the textures that one level of detail is drawn with */
typedef struct
{
	int number_of_textures;
	struct TEXTURE_STRUCT **textures;
} OBJECT_3D_TEXTURE_INFORMATION;

/* A part of an instance that can be moved; its place is relative to the parent. */
typedef struct OBJECT_3D_SUB_INSTANCE_STRUCT
{
	void *parent;
	char *sub_objects;
	unsigned int visible : 1;
	unsigned int requires_immediate_render : 1;
	unsigned int has_shadow : 1;
	unsigned int internal_lighting : 1;
	unsigned int billboard : 1;
	int unread_c;
	VECTOR position;
	float heading;
	float pitch;
	float roll;
	float intensity;
} OBJECT_3D_SUB_INSTANCE;

typedef struct OBJECT_3D_INSTANCE_STRUCT
{
	void *parent;
	object_3d_id_number scene_id;
	object_3d_id_number livery_id;
	float approximation_distance;
	VIEWPOINT vp;
	VECTOR view_position;
	VECTOR scale;
	unsigned int visible : 1;
	unsigned int inside_out : 1;
	unsigned int lit : 1;
	unsigned int has_shadow : 1;
	unsigned int translucent : 1;
	unsigned int billboard : 1;
	unsigned int fades : 1;							/* with the distance */
	unsigned int double_sided : 1;
	unsigned int joints_changed : 1;
	unsigned int fixed_approximation : 1;			/* always draw this level of detail */
	unsigned int approximation : 6;
	unsigned int translucency : 8;
	unsigned int number_of_texture_transforms : 8;
	struct SCENE_LIGHT_STRUCT *light;				/* app3d.h */
	char *sub_objects;
	OBJECT_3D_TEXTURE_INFORMATION *opaque_textures;
	OBJECT_3D_TEXTURE_INFORMATION *translucent_textures;
	object_3d_id_number **texture_transforms;		/* each at the id and the matrix of a TRACK_TEXTURE_TRANSFORM */
	VIEWPOINT *joint_instances;
	float height_above_ground;
} OBJECT_3D_INSTANCE;

#endif
