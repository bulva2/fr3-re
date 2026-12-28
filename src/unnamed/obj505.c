/* Object 505: original names and file unknown (names are addresses). */

#include <stdio.h>
#include <stdarg.h>
#include <debug.h>

char problem_log_buffer[1024];

// FUNCTION: 0x4f8000
void initialise_problem_log(void)
{
	reset_log_file("logfile\\problem.log");
}

// FUNCTION: 0x4f8010
void deinitialise_problem_log(void)
{
}

// FUNCTION: 0x4f8020
void problem_log_printf(const char *format, ...)
{
	va_list args;

	va_start(args, format);
	vsprintf(problem_log_buffer, format, args);
	va_end(args);
	log_printf("logfile\\problem.log", problem_log_buffer);
}
