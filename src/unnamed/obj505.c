/* Object 505: original names and file unknown (names are addresses). */

#include <stdio.h>
#include <stdarg.h>

extern void reset_log_file(char *filename);
extern void log_printf(char *filename, const char *format, ...);

char problem_log_buffer[1024];

// FUNCTION: 0x4f8000
void func_4f8000(void)
{
	reset_log_file("logfile\\problem.log");
}

// FUNCTION: 0x4f8010
void func_4f8010(void)
{
}

// FUNCTION: 0x4f8020
void func_4f8020(const char *format, ...)
{
	va_list args;

	va_start(args, format);
	vsprintf(problem_log_buffer, format, args);
	va_end(args);
	log_printf("logfile\\problem.log", problem_log_buffer);
}
