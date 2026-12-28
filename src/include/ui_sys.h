/* \modules5\ui\ui_sys and \modules5\ui\ui_draw: what the UI objects use of the UI system and of the drawing functions.
   Header name is ours; names are FR2's unless named by address. */
#ifndef UI_SYS_H
#define UI_SYS_H

#include <stdarg.h>
#include <memalloc.h>
#include <ui_object.h>

/* ui_sys/ui_sys.c */
extern MEMORY_POOL ui_memory_pool;
extern void copy_ui_defaults(int type, UI_OBJECT *obj);
extern UI_OBJECT *default_ui_text_object;
extern UI_OBJECT *default_ui_area_object;
extern UI_OBJECT *default_ui_graphic_object;
extern UI_OBJECT *default_ui_button_object;
extern UI_OBJECT *default_ui_screen_object;
extern UI_OBJECT *default_ui_listbox_object;
extern void set_ui_system_text_array(wchar_t **text_array, wchar_t **text_tags_array, int size);
extern wchar_t **get_ui_system_text_array(void);
extern wchar_t **get_ui_system_text_array_tags(void);
extern int get_ui_system_text_array_size(void);
extern void set_ui_system_texture_graphic_array(void **texture_graphic_array, wchar_t **texture_graphic_filenames_array, int size);
extern void **get_ui_system_texture_graphic_array(void);
extern int get_ui_system_texture_graphic_array_size(void);
extern UI_OBJECT *get_ui_object(UI_OBJECT *obj, wchar_t *id);
extern UI_OBJECT *copy_ui_object(UI_OBJECT *source);
extern UI_OBJECT *get_free_ui_object(void);
extern void set_free_ui_object(UI_OBJECT *obj);
extern void *get_texture_graphic_from_enum(UI_OBJECT *obj);

/* ui_sys/uiscript.c */
extern char *ui_file_tag_strings[];
extern void read_common_ui_script_file(void);
extern UI_OBJECT *get_common_ui_object(void);
extern UI_OBJECT *read_ui_script_file(char *filename);

/* ui_sys/uigfx.c */
extern void initialise_ui_graphics(void);
extern void deinitialise_ui_graphics(void);
extern void *create_ui_texture_graphic_collection(char *filename, int load_type, int usage_flags);
extern void *create_ui_texture_graphic(char *filename, int load_type, int usage_flags);
extern int get_texture_graphic_enum_from_filename(char *filename);
extern void *get_texture_graphic_from_filename(char *filename);

/* ui_sys/ui_funcs/ui_funcs.c */
extern void initialise_ui_global_functions(void);

/* ui_sys/ui_attrs */
extern void set_ui_object_attributes(UI_OBJECT *obj, va_list *args);
extern void set_object_attributes(UI_OBJECT *obj, ...);

/* ui_paint.c */
extern void set_ui_repaint_area(int x_min, int y_min, int x_max, int y_max);

/* ui_draw */
extern void ui_draw_button(float x1, float y1, float x2, float y2, int state, UI_OBJECT *obj);
extern void ui_draw_area(float x1, float y1, float x2, float y2, UI_OBJECT *obj);
extern int ui_clip_area(float *x_min, float *y_min, float *x_max, float *y_max);
extern void ui_get_clip_area(float *x_min, float *y_min, float *x_max, float *y_max);
extern void ui_set_viewport(float x1, float y1, float x2, float y2);
extern void ui_set_master_viewport(float x1, float y1, float x2, float y2);
extern void ui_get_master_viewport(float *x1, float *y1, float *x2, float *y2);
extern void ui_set_object_font(UI_OBJECT *obj);
extern int ui_draw_text(UI_OBJECT *obj, float x1, float y1, float x2, float y2);
extern int get_text_line_count(wchar_t *text, float x_size);
extern void ui_draw_texture_graphic(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);

/* \modules5\graphics: the current viewport and the size of a texture graphic */
typedef struct
{
	float x1;
	float y1;
	float x2;
	float y2;
} UI_VIEWPORT;

extern UI_VIEWPORT ui_viewport;
extern void get_ui_viewport(UI_VIEWPORT *viewport);
extern void set_ui_viewport(float x1, float y1, float x2, float y2);
extern void fill_rectangle(int x1, int y1, int x2, int y2, RGB_COLOUR colour);
extern void draw_texture_graphic(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern void set_texture_graphic_destroyed_function(void (*callback)(void *texture_graphic));
extern void destroy_texture_graphic(void *graphic);
extern void *create_texture_graphic_collection(MEMORY_POOL pool, char *filename, int load_type, int usage_flags);
extern void destroy_texture_graphic_collection(void *collection);
extern void *create_texture_graphic_from_collection(MEMORY_POOL pool, void *collection, char *name);
extern int is_texture_graphic_currently_loaded(void *graphic);
extern void get_texture_graphic_source_dimensions(void *graphic, int *width, int *height);

#endif
