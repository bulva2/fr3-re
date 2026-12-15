/* commandl.c: parameters given on the command line. */
#ifndef COMMANDL_H
#define COMMANDL_H

#include <vector.h>

extern void initialise_commandline_parameters(void);
extern void parse_application_commandline(int argc, char **argv);
extern char *get_commandline_parameter_track_name(void);
extern char *get_commandline_parameter_car_name(void);
extern int get_commandline_parameter_number_of_laps(void);
extern VECTOR *get_commandline_parameter_start_position(void);
extern char *get_commandline_parameter_comms(void);
extern char *get_commandline_parameter_ip(void);

#endif
