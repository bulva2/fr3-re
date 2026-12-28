/* \modules5\3d\pc\3dobjtex.c: what a 3D object database knows about its textures. Names and header name are ours. */
#ifndef _3DOBJTEX_H
#define _3DOBJTEX_H

#include <3dobjdb.h>
#include <inst3d.h>
#include <memalloc.h>
#include <obj3d.h>
#include <textlist.h>

typedef struct
{
	unsigned short missing : 1;
	unsigned short unknown_0_1 : 3;
	unsigned short alpha : 1;
	unsigned short u_clamped : 1;
	unsigned short v_clamped : 1;
	unsigned short bilinear : 1;
	unsigned short reducible : 1;
	unsigned short unknown_0_9 : 1;
	unsigned short unread_flag : 1;
	unsigned short bits_per_pixel_8 : 1;
	unsigned short has_liveries : 1;
	unsigned short unknown_0_13 : 1;
	unsigned short bits_per_pixel_4 : 1;
	unsigned short bits_per_pixel_16 : 1;
	unsigned char number_of_liveries;
	unsigned char livery_index;
} TEXTURE_FLAGS;

typedef struct TEXTURE_INFORMATION
{
	TEXTURE_FLAGS flags;
	int small_palette;
	struct TEXTURE_STRUCT *texture;
} TEXTURE_INFORMATION;

typedef struct TEXTURE_NAME_HASH
{
	int hash;
	int index;
	struct TEXTURE_NAME_HASH *next;
} TEXTURE_NAME_HASH;

extern void load_object_3d_textures(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *database, void *void_data, unsigned int storage);
extern void unload_object_3d_textures(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *database);
extern int get_object_3d_texture_has_small_palette(object_3d_id_number database_id, TEXTURE *texture);
extern void set_rendered_textures_allowed(int environment_maps, int shadows);
extern void set_3d_current_specular_texture(TEXTURE *texture);
extern TEXTURE *get_3d_current_specular_texture(void);
extern void initialise_3d_environment_map_textures(int number_of_textures, int width, int height);
extern void initialise_3d_shadow_textures(int number_of_textures, int width, int height);
extern void deinitialise_3d_shadow_textures(void);
extern void begin_3d_render_textures_stub(void);
extern void end_3d_render_textures_stub(void);
extern TEXTURE *get_3d_environment_map_texture(int player_index);
extern TEXTURE *get_3d_mirror_texture(int player_index);
extern TEXTURE *get_3d_shadow_texture(int shadow_index);
extern TEXTURE *get_3d_shadow_render_texture(void);
extern void preload_instance_3d_textures(OBJECT_3D_INSTANCE *instance);
extern void report_texture_list_usage(TEXTURE_LIST *list, char *name, int offset);

#endif
