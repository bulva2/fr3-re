/* Parameters given on the command line ("track:", "car:", "laps:", "start:", and in FR3 "comms:" and "ip:"). Names from FR2;
   get_commandline_parameter_comms/ip and their fields are ours. */

#include <stdio.h>
#include <string.h>
#include <vector.h>
#include <commandl.h>

typedef struct COMMANDLINE_PARAMETERS_STRUCT
{
	char car_name[64];
	char track_name[64];
	char comms[64];
	char ip[64];
	int number_of_laps;
	VECTOR start_position;
	unsigned char valid_car_name : 1;
	unsigned char valid_track_name : 1;
	unsigned char valid_number_of_laps : 1;
	unsigned char valid_start_position : 1;
	unsigned char valid_comms : 1;
	unsigned char valid_ip : 1;
} commandline_parameters_struct;

commandline_parameters_struct commandline_parameters;

// FUNCTION: 0x490bc0
void initialise_commandline_parameters(void)
{
	memset(&commandline_parameters, 0, sizeof(commandline_parameters));
}

// FUNCTION: 0x490be0
void parse_application_commandline(int argc, char **argv)
{
	int count;
	float x;
	float y;
	float z;

	for (count = 0; count < argc; count++)
	{
		if (!strnicmp("track:", argv[count], strlen("track:")))
		{
			commandline_parameters.valid_track_name = 1;
			sscanf(argv[count], "track:%s", commandline_parameters.track_name);
		}
		else if (!strnicmp("car:", argv[count], strlen("car:")))
		{
			commandline_parameters.valid_car_name = 1;
			sscanf(argv[count], "car:%s", commandline_parameters.car_name);
		}
		else if (!strnicmp("laps:", argv[count], strlen("laps:")))
		{
			commandline_parameters.valid_number_of_laps = 1;
			sscanf(argv[count], "laps:%d", &commandline_parameters.number_of_laps);
		}
		else if (!strnicmp("start:", argv[count], strlen("start:")))
		{
			commandline_parameters.valid_start_position = 1;
			sscanf(argv[count], "start:%f, %f, %f", &x, &y, &z);
			commandline_parameters.start_position.x = x;
			commandline_parameters.start_position.y = y;
			commandline_parameters.start_position.z = z;
			commandline_parameters.start_position.w = 0;
		}
		else if (!strnicmp("comms:", argv[count], strlen("comms:")))
		{
			commandline_parameters.valid_comms = 1;
			sscanf(argv[count], "comms:%s", commandline_parameters.comms);
		}
		else if (!strnicmp("ip:", argv[count], strlen("ip:")))
		{
			commandline_parameters.valid_ip = 1;
			sscanf(argv[count], "ip:%s", commandline_parameters.ip);
		}
	}
}

// FUNCTION: 0x490de0
char *get_commandline_parameter_track_name(void)
{
	char *track_name = 0;

	if (commandline_parameters.valid_track_name)
		track_name = commandline_parameters.track_name;
	return track_name;
}

// FUNCTION: 0x490e00
char *get_commandline_parameter_car_name(void)
{
	char *car_name = 0;

	if (commandline_parameters.valid_car_name)
		car_name = commandline_parameters.car_name;
	return car_name;
}

// FUNCTION: 0x490e20
int get_commandline_parameter_number_of_laps(void)
{
	int number_of_laps = 0;

	if (commandline_parameters.valid_number_of_laps)
		number_of_laps = commandline_parameters.number_of_laps;
	return number_of_laps;
}

// FUNCTION: 0x490e40
VECTOR *get_commandline_parameter_start_position(void)
{
	VECTOR *start_position = 0;

	if (commandline_parameters.valid_start_position)
		start_position = &commandline_parameters.start_position;
	return start_position;
}

// FUNCTION: 0x490e60
char *get_commandline_parameter_comms(void)
{
	char *comms = 0;

	if (commandline_parameters.comms)
		comms = commandline_parameters.comms;
	return comms;
}

// FUNCTION: 0x490e80
char *get_commandline_parameter_ip(void)
{
	char *ip = 0;

	if (commandline_parameters.ip)
		ip = commandline_parameters.ip;
	return ip;
}
