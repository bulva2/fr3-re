#ifndef _3DRELIST_H
#define _3DRELIST_H

typedef struct SCENE_SLOT_DRAWING_LIST
{
	struct SCENE_SLOT_DRAWING_LIST *pred;
	struct SCENE_SLOT_DRAWING_LIST *succ;
	int used;
	int type;
	void *texture_information;
	float z;
	int inside_out;
	void *object;
	void *instance;
	char unknown_24[0x20];
} SCENE_SLOT_DRAWING_LIST;

typedef struct
{
	SCENE_SLOT_DRAWING_LIST *zbuffered_list;
	SCENE_SLOT_DRAWING_LIST *nonzbuffered_sorted_list;
	SCENE_SLOT_DRAWING_LIST *last_nonzbuffered_insert_point;
	SCENE_SLOT_DRAWING_LIST *scene_slot_array;
	int maximum_number_of_scene_slots;
} D_RENDER_LIST;

extern D_RENDER_LIST *current_3d_render_list;

extern void initialise_3d_render_list_system(void);
extern SCENE_SLOT_DRAWING_LIST *get_3d_scene_slot(void);
extern void add_scene_slot_to_free_list(SCENE_SLOT_DRAWING_LIST *slot);
extern void reset_3d_scene_render_list_system(void);
extern D_RENDER_LIST *create_3d_scene_render_list(void);
extern void set_current_3d_render_list(D_RENDER_LIST *render_list);
extern D_RENDER_LIST *get_current_3d_render_list(void);
extern void clear_3d_scene_zbuffered_objects(void);
extern void clear_3d_scene_nonzbuffered_objects(void);
extern SCENE_SLOT_DRAWING_LIST *insert_zsorted_scene_slot_into_list(SCENE_SLOT_DRAWING_LIST *list, SCENE_SLOT_DRAWING_LIST *object);

#endif
