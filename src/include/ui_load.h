/* \fr3\source\ui\ui_scrns\ui_load.c: the loading screen, a full-screen picture with nine bars that light up one after the other. Header
   name is ours. */
#ifndef UI_LOAD_H
#define UI_LOAD_H

extern void create_loading_screen_graphics(void);
extern void destroy_loading_screen_graphics(void);
extern void stop_loading_screen(void);
extern void start_loading_screen(float minimum_time, int show_text);

#endif
