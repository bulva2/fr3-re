/* uigraphc.c: loading the UI scripts and the graphics that all menus share: the key pictures of the PC version and one picture for every
   livery of every car. Header name is ours. */
#ifndef UIGRAPHC_H
#define UIGRAPHC_H

#include <ent_data.h>
#include <rgb.h>

extern void load_ui_graphics(void);
extern void destroy_ui_graphics(void);
extern void *get_car_selected_livery_graphic(DATABASE_CAR *car, int livery);
extern void *get_car_livery_graphic(int car_id, int livery);
extern void *get_enter_graphic(void);
extern void *get_escape_graphic(void);
extern void *get_key_c_graphic(void);
extern void get_ribbon_graphic_filename(struct DATABASE_TRACK_STRUCT *track_data, char *filename, RGB_COLOUR *colour);

#endif
