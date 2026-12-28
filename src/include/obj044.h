/* obj044.c: the loading screen drawn while something else is busy. Header name is ours. */
#ifndef OBJ044_H
#define OBJ044_H

extern int begin_loading_screen_display(int (*fn)(void));
extern int end_loading_screen_display(void);
extern int get_loading_screen_displayed(void);

#endif
