/* \modules5\...\debug: error reporting (src/unnamed/debug.c). Header name is ours. */
#ifndef DEBUG_H
#define DEBUG_H

extern void set_error_location(const char *file, int line, int flags);
extern void error_printf(const char *fmt, ...);
extern void reset_log_file(const char *filename);
extern void log_printf(const char *filename, const char *fmt, ...);

#endif
