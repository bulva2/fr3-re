/* Functions of one menu that another one uses. Header name is ours. */
#ifndef UI_SUB_H
#define UI_SUB_H

#include <ent_data.h>
#include <ui_object.h>

extern void net_search_draw_loading_bar(void);
extern void net_search_load_graphics(void);
extern void net_search_free_graphics(void);
extern void set_select_bar_position(UI_OBJECT *screen, UI_OBJECT *item, int position, int unused);
extern DATABASE_CAR *get_selected_challenge_car(void);
extern void reset_net_menu_current_button(void);

#endif
