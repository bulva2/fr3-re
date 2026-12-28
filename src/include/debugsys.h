/* debug.c: the debug system's set-up and debug_printf(). Header name is ours. */
#ifndef DEBUGSYS_H
#define DEBUGSYS_H

extern void set_debug_box_mode(int mode);
extern void set_debug_overlay_mode(int mode);
extern void suppress_debug_log_timing_info(int flag);
extern void initialise_debug_system(int log_enabled);
extern void debug_printf(const char *format, ...);

#endif
