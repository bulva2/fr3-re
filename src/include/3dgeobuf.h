/* \modules5\3d\pc\3dgeobuf.c: the geometry that waits for being drawn, sorted by texture; 3ddraw.c fills it, the renderers (3dr_*.c) draw
   it. Names and header name are ours. */
#ifndef _3DGEOBUF_H
#define _3DGEOBUF_H

#include <vector.h>
#include <matrix.h>
#include <inst3d.h>
#include <3dobjdb.h>
#include <3dscene.h>
#include <texture.h>

#define NUMBER_OF_TEXTURE_HASHES 64
#define MAXIMUM_TEXTURE_GROUPS 0x400

/* an OBJECT_3D_ID_BITS, read in two halves */
typedef struct
{
	unsigned short type;
	unsigned short index;
} OBJECT_3D_TEXTURE_ID;

/* an object with translucent surfaces that waits for being drawn */
typedef struct TRANSLUCENT_OBJECT
{
	VIEWPOINT vp;
	VECTOR position;
	object_3d_id_number geometry_id;
	VECTOR scale;
	unsigned int clipped : 1;
	float intensity;
	void *light;
	struct TRANSLUCENT_OBJECT *succ;
} TRANSLUCENT_OBJECT;

/* an object whose solid surfaces are drawn sorted by texture */
typedef struct GEOMETRY_SLOT
{
	VIEWPOINT world;
	VECTOR ambient;
	VECTOR diffuse;
	VECTOR light_direction;
	OBJECT_3D_DATABASE_INFO *database;
	OBJECT_3D *geometry;
	int outcode;							/* not 0: it has to be clipped */
	int unread_7c;
	int reflective;
	float intensity;
	float translucency;
	struct GEOMETRY_SURFACE *surfaces;
	OBJECT_3D_INSTANCE *instance;
	struct GEOMETRY_SLOT *succ;
} GEOMETRY_SLOT;

typedef struct GEOMETRY_SURFACE
{
	OBJECT_3D_SURFACE *surface;
	GEOMETRY_SLOT *slot;
	struct GEOMETRY_SURFACE *succ;
	struct GEOMETRY_SURFACE *pred;
} GEOMETRY_SURFACE;

/* the surfaces with the same textures */
typedef struct TEXTURE_GROUP
{
	TEXTURE *texture;
	TEXTURE *dark_texture;
	TEXTURE *shadow_texture;
	GEOMETRY_SURFACE *head;
	GEOMETRY_SURFACE *tail;
	struct TEXTURE_GROUP *succ;
} TEXTURE_GROUP;

typedef struct
{
	int number_of_groups;
	TEXTURE_GROUP groups[MAXIMUM_TEXTURE_GROUPS];
} TEXTURE_GROUP_POOL;

typedef struct
{
	int used;
	TEXTURE_GROUP *groups[NUMBER_OF_TEXTURE_HASHES];
} TEXTURE_GROUP_TABLE;

/* an object that shadows fall on */
typedef struct BUFFERED_SHADOWS
{
	object_3d_id_number geometry_id;
	VIEWPOINT *vp;
	SCENE_SHADOW *shadows;
	GEOMETRY_SLOT *slot;
	struct BUFFERED_SHADOWS *succ;
} BUFFERED_SHADOWS;

extern void initialise_geometry_buffers(void);
extern GEOMETRY_SLOT *add_geometry_slot(OBJECT_3D_DATABASE_INFO *database, OBJECT_3D *geometry, int outcode);
extern TEXTURE_GROUP *get_texture_group(GEOMETRY_SLOT *slot, TEXTURE_GROUP_TABLE *table, TEXTURE_GROUP_POOL *pool);
extern GEOMETRY_SURFACE *add_surface_to_texture_group(GEOMETRY_SLOT *slot, TEXTURE_GROUP *group);
extern void add_geometry_slot_surfaces(GEOMETRY_SLOT *slot);
extern void add_geometry_slot_translucent_surfaces(GEOMETRY_SLOT *slot);
extern void add_buffered_shadows(VIEWPOINT *vp, object_3d_id_number geometry_id, SCENE_SHADOW *shadows, GEOMETRY_SLOT *slot);
extern void draw_geometry_buffers(void);
extern void draw_translucent_geometry_buffers(void);
extern void draw_buffered_shadows(void);
extern void draw_geometry_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *vp, OBJECT_3D_INSTANCE *instance);

/* the renderers */
extern void ffp1_initialise_buffered_surfaces(void);
extern void ffp2_initialise_buffered_surfaces(void);
extern void vps1_initialise_buffered_surfaces(void);
extern void vps2_initialise_buffered_surfaces(void);
extern void ffp1_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void ffp2_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void vps1_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void vps2_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void ffp1_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void ffp2_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void vps1_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void vps2_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void ffp1_render_buffered_surfaces(void);
extern void ffp2_render_buffered_surfaces(void);
extern void vps1_render_buffered_surfaces(void);
extern void vps2_render_buffered_surfaces(void);
extern void ffp1_render_buffered_translucent_surfaces(void);
extern void ffp2_render_buffered_translucent_surfaces(void);
extern void vps1_render_buffered_translucent_surfaces(void);
extern void vps2_render_buffered_translucent_surfaces(void);
extern void ffp1_render_object_3d_buffered_shadows(BUFFERED_SHADOWS *surface);
extern void ffp2_render_object_3d_buffered_shadows(BUFFERED_SHADOWS *surface);
extern void vps1_render_object_3d_buffered_shadows(BUFFERED_SHADOWS *surface);
extern void vps2_render_object_3d_buffered_shadows(BUFFERED_SHADOWS *surface);
extern void ffp1_draw_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *vp, OBJECT_3D_INSTANCE *instance);
extern void ffp2_draw_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *vp, OBJECT_3D_INSTANCE *instance);
extern void vps1_draw_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *vp, OBJECT_3D_INSTANCE *instance);
extern void vps2_draw_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *vp, OBJECT_3D_INSTANCE *instance);

extern GEOMETRY_SURFACE *get_free_geometry_surface(void);

#endif
