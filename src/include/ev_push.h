/* More of \modules5\input\ev_stack.c. Kept out of ev_stack.h, where more declarations would move event.c's globals.
   Header name is ours. */
#ifndef EV_PUSH_H
#define EV_PUSH_H

extern void push_events(void (*function)(void), char *name);
extern void push_overlay_events(void (*function)(void), char *name);
extern void push_stop_events(void);
extern void pop_events(void (*function)(void));
extern void pop_to_stop_events(void);

#endif
