/* \modules5\ui\ui_sys and \modules5\ui\ui_draw: what the UI objects use of the UI system and of the drawing functions.
   Header name is ours; names are FR2's unless named by address. */
#ifndef UI_SYS_H
#define UI_SYS_H

#include <memalloc.h>
#include <ui_object.h>

/* ui_sys/ui_sys.c */
extern MEMORY_POOL ui_memory_pool;
extern void copy_ui_defaults(int type, UI_OBJECT *obj);
extern wchar_t **get_ui_system_text_array(void);
extern UI_OBJECT *get_free_ui_object(void);
extern void set_free_ui_object(UI_OBJECT *obj);
extern void *get_texture_graphic_from_enum(UI_OBJECT *obj);

/* ui_sys/ui_attrs */
extern void set_ui_object_attributes(UI_OBJECT *obj, void *pargs);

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
extern int func_48f710(wchar_t *text, float x_size);
extern void ui_draw_texture_graphic(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);

/* \modules5\graphics: the current viewport and the size of a texture graphic */
extern float data_73a470;
extern float data_73a474;
extern float data_73a478;
extern float data_73a47c;
extern void func_425770(float x1, float y1, float x2, float y2);
extern void func_418300(int x1, int y1, int x2, int y2, RGB_COLOUR colour);
extern void func_421370(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern int func_4235d0(void *graphic);
extern void func_423470(void *graphic, int *width, int *height);

#endif
