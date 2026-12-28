/* \fr3\source\appnet\appnet.c: a network race. The server and the clients each go through a list of states until the race runs, and then
   send their variables around. The names of the states and messages are the file's own (the tables below), most others are ours. */

#include <string.h>

#include <db_track.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <gamepool.h>
#include <gametype.h>
#include <gf_extrn.h>
#include <linklist.h>
#include <netgame.h>
#include <network.h>

#include "../database/db_car.h"

#define ELEMENT_DATA(element) ((void *)((unsigned int)(element) + sizeof(LINKED_LIST_ELEMENT)))

#define NETWORK_BUFFER_SIZE 0x2000
#define NETWORK_UPDATE_TIME 0.125f
#define REWARD_TYPE_CAR 1

/* the session's criteria (get_network_session_criteria) */
#define CRITERIA_TRACK 0
#define CRITERIA_CAR_GROUP 1
#define CRITERIA_LAPS 4

/* see network_server_state_names */
enum
{
	SERVER_STATE_INVALID,
	SERVER_STATE_WAITING_FOR_CONNECTION_ID,
	SERVER_STATE_WAITING_FOR_CLIENTS,
	SERVER_STATE_DISABLE_ALL_NETWORK_CARS,
	SERVER_STATE_WAIT_FOR_CLIENT_INITIAL_DATA,
	SERVER_STATE_TRANSMIT_INITIAL_DATA,
	SERVER_STATE_TRANSMIT_VARIABLES
};

/* see network_client_state_names */
enum
{
	CLIENT_STATE_INVALID,
	CLIENT_STATE_WAITING_FOR_CONNECTION_ID,
	CLIENT_STATE_WAIT_FOR_RETURN_TO_UI,
	CLIENT_STATE_WAIT_FOR_LOAD_RACE,
	CLIENT_STATE_LOAD_RACE,
	CLIENT_STATE_WAIT_FOR_INGAME,
	CLIENT_STATE_TRANSMIT_INITIAL_DATA,
	CLIENT_STATE_WAIT_FOR_SERVER_INITIAL_DATA,
	CLIENT_STATE_TRANSMIT_VARIABLES
};

/* see network_machine_state_names */
enum
{
	RACE_MACHINE_STATE_INVALID,
	RACE_MACHINE_STATE_CAR_SELECT,
	RACE_MACHINE_STATE_INGAME,
	RACE_MACHINE_STATE_READY,
	RACE_MACHINE_STATE_SETTINGS,
	RACE_MACHINE_STATE_UI
};

/* see network_message_names; the last four are in netgame.h */
enum
{
	RACE_MESSAGE_INVALID,
	RACE_MESSAGE_ASSIGN_ID,
	RACE_MESSAGE_INVALIDATE_PARTICIPANTS,
	RACE_MESSAGE_PAUSE_RACE,
	RACE_MESSAGE_LOAD_RACE,
	RACE_MESSAGE_START_COUNTDOWN,
	RACE_MESSAGE_MEMBERS,
	RACE_MESSAGE_NEGOTIATE_ID,
	RACE_MESSAGE_START_POSITION,
	RACE_MESSAGE_STATE,
	RACE_MESSAGE_NETWORK_VARIABLES,
	RACE_MESSAGE_PARTICIPANT
};

/* the start of each message in a packet */
typedef struct
{
	float time;
	unsigned char type;
	unsigned char machine_id;
	unsigned short size;
} NETWORK_MESSAGE;

typedef struct
{
	NETWORK_PACKET_HEADER header;
	char data[NETWORK_BUFFER_SIZE - sizeof(NETWORK_PACKET_HEADER)];
} NETWORK_BUFFER;

/* RACE_MESSAGE_PARTICIPANT */
typedef struct
{
	int car_id;
	int livery;
} PARTICIPANT_MESSAGE;

/* the known members */
typedef struct
{
	char unknown_0[2];
	unsigned char active;
} PHYSICS_CUBE;

typedef struct
{
	char unknown_0[0x70];
	unsigned int visible : 1;
} CAR_INSTANCE;

typedef struct RACE_SETUP_STRUCT RACE_SETUP;
typedef struct RACE_PARTICIPANT_STRUCT RACE_PARTICIPANT;

extern float frame_time;
extern int game_seed;		/* the seed of a second random number generator, see random.h */

extern int get_reward_unlocked(int type, int index);
extern int get_ui_error_screen_drawable(void);
extern void set_game_flow_ui_module_state(int state);
extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_track_database(void);
extern wchar_t *char_to_wchar(wchar_t *wstring, unsigned char *string);
extern char *get_network_player_name_setting(void);
extern void start_race_from_ui(ENTITY *session);
extern int get_camera_sequence_active(ENTITY *session);
extern ENTITY *get_session_entity(void);
extern void initialise_standings(void);
extern RACE_SETUP *get_gameflow_next_race_setup(void);
extern void set_gameflow_disconnected_message_required(int x);
extern void disable_network_car(ENTITY *car);
extern void enable_network_car(ENTITY *car);
extern void set_rigid_body_active(PHYSICS_CUBE *cube, int a);
extern void set_race_setup_track_name(RACE_SETUP *setup, char *track_name);
extern void set_race_setup_gameplay_type(RACE_SETUP *setup, int gameplay_type);
extern void set_race_setup_number_of_laps(RACE_SETUP *setup, int number_of_laps);
extern RACE_PARTICIPANT *add_race_setup_participant(RACE_SETUP *setup, char *car_name, int car_control_type, int player_index, int team_index);
extern void set_race_participant_car_livery_type(RACE_PARTICIPANT *participant, int livery);
extern void set_race_participant_machine_id(RACE_PARTICIPANT *participant, int machine_id);

/* net.c, netses.c, netplayer.c and pc\netmat.c */
extern void close_network_session(void);
extern int get_network_role(void);
extern void send_network_data(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int system, int type, const char *data, int size,
	int guaranteed);
extern int receive_network_data(NETWORK_SESSION *session, NETWORK_MACHINE **from, int system_only, char *buffer, int *size);
extern int join_network_session(NETWORK_SESSION *session, int id);
extern void leave_network_session(int tell_others);
extern int get_network_session_criteria(NETWORK_SESSION *session, int index);
extern NETWORK_MACHINE *get_network_session_local_machine(NETWORK_SESSION *session);
extern void set_network_session_local_machine(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern void set_network_session_server(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern void set_network_player_name(NETWORK_PLAYER *player, const wchar_t *name);
extern int *get_unread_network_system_value(void);
extern void network_stub_433d50(NETWORK_MACHINE *machine, int *x);
extern void destroy_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern void reset_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);

/* netvar.c */
extern void initialise_network_variables(void);
extern void deinitialise_network_variables(void);
extern void reset_network_variables(void);
extern int pack_network_variables(char *buffer, int unused);
extern void unpack_network_variables(NETWORK_MESSAGE *header, char *buffer);
extern void update_received_network_variables(int machine_id);
extern void update_remote_network_variables(void);

/* netmem.c */
extern void clear_network_race_machine_flags(void);
extern NETWORK_RACE_MACHINE *add_network_race_machine(NETWORK_MACHINE *network_machine, int server);
extern void remove_network_race_machine(NETWORK_RACE_MACHINE *machine);
extern void remove_all_network_race_machines(void);
extern int get_number_of_network_race_machines(void);
extern void set_local_network_race_machine(NETWORK_RACE_MACHINE *machine);
extern NETWORK_RACE_MACHINE *get_server_network_race_machine(void);
extern void set_local_network_race_machine_state(int state);
extern void set_network_race_machine_state(int id, int state);
extern int all_network_race_clients_in_state(int state);
extern void set_network_race_machine_received(NETWORK_RACE_MACHINE *machine, int x);
extern int get_network_race_clients_received(int *received);
extern int local_network_race_machine_in_state(int state);
extern int server_network_race_machine_in_state(int state);

char *network_connection_type_names[] =
{
	"INVALID",
	"SERVER",
	"CLIENT"
};
char *network_server_state_names[] =
{
	"INVALID",
	"WAITING_FOR_CONNECTION_ID",
	"WAITING_FOR_CLIENTS",
	"DISABLE_ALL_NETWORK_CARS",
	"WAIT_FOR_CLIENT_INITIAL_DATA",
	"TRANSMIT_INITIAL_DATA",
	"TRANSMIT_VARIABLES"
};
char *network_client_state_names[] =
{
	"INVALID",
	"WAITING_FOR_CONNECTION_ID",
	"WAIT_FOR_RETURN_TO_UI",
	"WAIT_FOR_LOAD_RACE",
	"LOAD_RACE",
	"WAIT_FOR_INGAME",
	"TRANSMIT_INITIAL_DATA",
	"WAIT_FOR_SERVER_INITIAL_DATA",
	"TRANSMIT_VARIABLES"
};
char *network_machine_state_names[] =
{
	"INVALID",
	"CAR_SELECT",
	"INGAME",
	"READY",
	"SETTINGS",
	"UI"
};
char *network_message_names[] =
{
	"INVALID",
	"ASSIGN_ID",
	"INVALIDATE_PARTICIPANTS",
	"PAUSE_RACE",
	"LOAD_RACE",
	"START_COUNTDOWN",
	"MEMBERS",
	"NEGOTIATE_ID",
	"START_POSITION",
	"STATE",
	"NETWORK_VARIABLES",
	"PARTICIPANT",
	"PLAYER_RANKINGS",
	"GAMEPLAY_MESSAGE_PER_LAP",
	"GAMEPLAY_MESSAGE_FINISHING_POSITIONS",
	"GAMEPLAY_MESSAGE_END_RACE"
};
NETWORK_SESSION *network_session = 0;
NETWORK_MACHINE *network_machine = 0;
NETWORK_SESSION_SEARCH *network_search = 0;
int network_race_paused = 0;
int network_race_initialised = 0;
int network_client_state = CLIENT_STATE_INVALID;
int network_server_state = SERVER_STATE_INVALID;
int network_connection_type = NETWORK_CONNECTION_NONE;

char network_outgoing_message[NETWORK_BUFFER_SIZE];
NETWORK_BUFFER network_incoming_buffer;
float time_since_last_send;
void (*network_race_finishing_positions_function)(RESULTS_MESSAGE *results);
float network_race_time;
void (*network_race_end_race_callback)(void);
void (*network_race_player_rankings_callback)(LATENCIES_MESSAGE *latencies);
void (*network_race_lap_function_ptr)(int id, int laps_completed, float lap_time, float race_time, int finished);

void reset_network_race(void);
void update_network_server_state(void);
void update_network_client_state(void);
void check_network_race_connection(void);
int receive_network_race_messages(int message);
void process_network_race_server_message(NETWORK_MACHINE *machine, NETWORK_BUFFER *packet, NETWORK_MESSAGE *message, void *data);
void process_network_race_client_message(NETWORK_MACHINE *machine, NETWORK_BUFFER *packet, NETWORK_MESSAGE *message, void *data);
void send_network_variables(void);
void write_network_message_header(int type, int id, int size, char *buffer);
void send_network_message_to_state(int state, char *message, int size);
void pass_on_network_message_to_state(int state, NETWORK_MACHINE *from, char *message, int size);
void send_network_message_to_all(char *message, int size);
void pass_on_network_message(NETWORK_MACHINE *from, char *message, int size);
void add_network_machine_message(NETWORK_MACHINE *machine, char *message, int size);
void flush_network_messages(void);
void flush_network_machine_messages(NETWORK_MACHINE *machine);
void set_network_car_active(ENTITY *car, int x);
void set_remote_network_cars_active(int x);
NETWORK_SESSION *get_network_race_session(void);
void set_network_connection_type(int connection_type);
NETWORK_MACHINE *get_network_race_session_machine(int id);
void set_network_client_state(int state);
void set_network_server_state(int state);
void update_network_race_settings(void);
void add_network_race_participants(void);
void set_network_race_machine_default_car(NETWORK_RACE_MACHINE *machine);
void set_network_race_machine_car(int car_id, int livery, NETWORK_RACE_MACHINE *machine);
void send_local_network_race_participant(NETWORK_MACHINE *machine);
void send_network_race_participants(NETWORK_MACHINE *machine);
void send_network_race_start_positions(void);
void send_load_network_race(void);
void create_local_network_machine(void);
void destroy_network_race_search(void);
void leave_network_race_session(void);

// FUNCTION: 0x491ab0
void initialise_network_race_system(void)
{
	initialise_network_variables();
	reset_network_race();
	network_race_initialised = 1;
}

// FUNCTION: 0x491ad0
void reset_network_race(void)
{
	network_race_paused = 0;
	network_race_time = 0.0f;
	time_since_last_send = 0.0f;
	clear_network_race_machine_flags();
	reset_network_variables();
}

// FUNCTION: 0x491b00
void deinitialise_network_race_system(void)
{
	remove_all_network_race_machines();
	deinitialise_network_variables();
	network_client_state = CLIENT_STATE_INVALID;
	network_server_state = SERVER_STATE_INVALID;
	network_connection_type = NETWORK_CONNECTION_NONE;
	network_race_initialised = 0;
}

// FUNCTION: 0x491b30
void start_network_race(void)
{
	int connection_type = get_network_role();

	set_network_connection_type(connection_type);
	switch (connection_type)
	{
		case NETWORK_CONNECTION_SERVER:
			set_local_network_race_machine(add_network_race_machine(get_network_session_server(network_session), 1));
			set_network_server_state(SERVER_STATE_WAITING_FOR_CONNECTION_ID);
			break;
		case NETWORK_CONNECTION_CLIENT:
			set_network_client_state(CLIENT_STATE_WAITING_FOR_CONNECTION_ID);
			break;
	}
}

/* Runs once a frame. */
// FUNCTION: 0x491b80
void update_network_race_system(void)
{
	if (network_race_initialised && network_session)
	{
		network_race_time += frame_time;
		time_since_last_send += frame_time;
		switch (network_connection_type)
		{
			case NETWORK_CONNECTION_SERVER:
				update_network_server_state();
				break;
			case NETWORK_CONNECTION_CLIENT:
				update_network_client_state();
				break;
		}
		check_network_race_connection();
		flush_network_messages();
	}
}

// FUNCTION: 0x491c00
void update_network_server_state(void)
{
	switch (network_server_state)
	{
		case SERVER_STATE_WAITING_FOR_CONNECTION_ID:
			if (receive_network_race_messages(0))
			{
				int server_ready = local_network_race_machine_in_state(RACE_MACHINE_STATE_READY);
				int clients_ready = all_network_race_clients_in_state(RACE_MACHINE_STATE_READY);
				int number = get_number_of_network_race_machines();

				if (server_ready && clients_ready && number > 1)
				{
					set_game_flow_ui_module_state(2);
					set_network_server_state(SERVER_STATE_WAITING_FOR_CLIENTS);
				}
			}
			break;
		case SERVER_STATE_WAITING_FOR_CLIENTS:
			if (receive_network_race_messages(RACE_MESSAGE_STATE))
			{
				if (get_ui_error_screen_drawable())
				{
					set_local_network_race_machine_state(RACE_MACHINE_STATE_UI);
					set_network_server_state(SERVER_STATE_WAITING_FOR_CONNECTION_ID);
				}
				else
				{
					send_network_race_start_positions();
					send_load_network_race();
					add_network_race_participants();
					gameflow_start_network_race();
					initialise_standings();
					set_network_server_state(SERVER_STATE_DISABLE_ALL_NETWORK_CARS);
				}
			}
			break;
		case SERVER_STATE_DISABLE_ALL_NETWORK_CARS:
			if (receive_network_race_messages(0))
			{
				if (local_network_race_machine_in_state(RACE_MACHINE_STATE_INGAME))
				{
					set_remote_network_cars_active(0);
					set_network_server_state(SERVER_STATE_WAIT_FOR_CLIENT_INITIAL_DATA);
				}
			}
			break;
		case SERVER_STATE_WAIT_FOR_CLIENT_INITIAL_DATA:
			if (receive_network_race_messages(RACE_MESSAGE_NETWORK_VARIABLES))
			{
				int received = 0;

				if (get_network_race_clients_received(&received))
					set_network_server_state(SERVER_STATE_TRANSMIT_INITIAL_DATA);
			}
			break;
		case SERVER_STATE_TRANSMIT_INITIAL_DATA:
			if (receive_network_race_messages(0))
			{
				send_network_variables();
				set_network_server_state(SERVER_STATE_TRANSMIT_VARIABLES);
			}
			break;
		case SERVER_STATE_TRANSMIT_VARIABLES:
			if (local_network_race_machine_in_state(RACE_MACHINE_STATE_UI))
				set_network_server_state(SERVER_STATE_WAITING_FOR_CONNECTION_ID);
			else if (receive_network_race_messages(RACE_MESSAGE_NETWORK_VARIABLES))
			{
				if (time_since_last_send > NETWORK_UPDATE_TIME && !network_race_paused)
					send_network_variables();
				update_remote_network_variables();
			}
			break;
		default:
#line 772 "\fr3\source\appnet\appnet.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unhandled server state type %d (%s)", network_server_state, network_server_state_names[network_server_state]);
			break;
	}
}

// FUNCTION: 0x491e20
void update_network_client_state(void)
{
	switch (network_client_state)
	{
		case CLIENT_STATE_WAITING_FOR_CONNECTION_ID:
			receive_network_race_messages(0);
			break;
		case CLIENT_STATE_WAIT_FOR_RETURN_TO_UI:
			if (local_network_race_machine_in_state(RACE_MACHINE_STATE_UI))
				set_network_client_state(CLIENT_STATE_WAIT_FOR_LOAD_RACE);
			break;
		case CLIENT_STATE_WAIT_FOR_LOAD_RACE:
			receive_network_race_messages(RACE_MESSAGE_LOAD_RACE);
			break;
		case CLIENT_STATE_LOAD_RACE:
			if (receive_network_race_messages(0))
			{
				add_network_race_participants();
				gameflow_start_network_race();
				set_network_client_state(CLIENT_STATE_WAIT_FOR_INGAME);
			}
			break;
		case CLIENT_STATE_WAIT_FOR_INGAME:
			if (receive_network_race_messages(0))
			{
				if (local_network_race_machine_in_state(RACE_MACHINE_STATE_INGAME))
				{
					set_remote_network_cars_active(0);
					set_network_client_state(CLIENT_STATE_TRANSMIT_INITIAL_DATA);
				}
			}
			break;
		case CLIENT_STATE_TRANSMIT_INITIAL_DATA:
			if (receive_network_race_messages(0))
			{
				if (get_server_network_race_machine() && server_network_race_machine_in_state(RACE_MACHINE_STATE_INGAME))
				{
					send_network_variables();
					set_network_client_state(CLIENT_STATE_WAIT_FOR_SERVER_INITIAL_DATA);
				}
			}
			break;
		case CLIENT_STATE_WAIT_FOR_SERVER_INITIAL_DATA:
			if (receive_network_race_messages(RACE_MESSAGE_NETWORK_VARIABLES))
			{
				NETWORK_RACE_MACHINE *server = get_server_network_race_machine();

				if (server && server->variables_received)
				{
					set_remote_network_cars_active(1);
					set_network_client_state(CLIENT_STATE_TRANSMIT_VARIABLES);
				}
			}
			break;
		case CLIENT_STATE_TRANSMIT_VARIABLES:
			if (local_network_race_machine_in_state(RACE_MACHINE_STATE_UI))
				set_network_client_state(CLIENT_STATE_WAIT_FOR_LOAD_RACE);
			else if (receive_network_race_messages(RACE_MESSAGE_NETWORK_VARIABLES))
			{
				if (time_since_last_send > NETWORK_UPDATE_TIME && !network_race_paused)
					send_network_variables();
				update_remote_network_variables();
			}
			break;
		default:
#line 1114 "\fr3\source\appnet\appnet.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unhandled client state type %d (%s)", network_client_state, network_client_state_names[network_client_state]);
			break;
	}
}

/* The session is over when the network system has left it. */
// FUNCTION: 0x491fd0
void check_network_race_connection(void)
{
	switch (get_network_state())
	{
		case 2:
		case 3:
		case 4:
		case NETWORK_STATE_CONNECTED:
		case 6:
		case NETWORK_STATE_LEAVING:
			break;
		case NETWORK_STATE_LEFT:
			{
				NETWORK_RACE_MACHINE *machine = get_local_network_race_machine();

				if (machine && machine->state == RACE_MACHINE_STATE_INGAME)
					gameflow_abort_network_race();
				remove_all_network_race_machines();
				leave_network_race_session();
			}
			break;
	}
}

/* Handles everything that has arrived; the message the caller waits for isn't used.
   Source uncertain (docs/uncertain-matches.md): "message_data = 0;" has no effect, but without it three values change their places on the stack. */
// FUNCTION: 0x492020
int receive_network_race_messages(int message_type)
{
	int packet_size = 0;
	NETWORK_MACHINE *machine = 0;
	int received;

	received = receive_network_data(network_session, &machine, 0, (char *)&network_incoming_buffer, &packet_size);
	while (received != RECEIVED_NOTHING)
	{
		NETWORK_BUFFER *packet = &network_incoming_buffer;
		int offset = 0;
		char *data = packet->data;

		if (received == RECEIVED_MESSAGE)
		{
			while (offset < packet->header.length)
			{
				NETWORK_MESSAGE *message;
				char *message_data;
				int type;
				int total;
				int size;

				message = (NETWORK_MESSAGE *)data;
				type = message->type;
				data += sizeof(NETWORK_MESSAGE);
				message_data = data;
				size = message->size;
				data += size;
				total = size + sizeof(NETWORK_MESSAGE);
				if (network_connection_type == NETWORK_CONNECTION_SERVER)
				{
					if (type == RACE_MESSAGE_NETWORK_VARIABLES || type == RACE_MESSAGE_PAUSE_RACE)
						pass_on_network_message_to_state(RACE_MACHINE_STATE_INGAME, machine, (char *)message, total);
					else if (type == RACE_MESSAGE_PARTICIPANT || type == RACE_MESSAGE_STATE)
						pass_on_network_message(machine, (char *)message, total);
				}
				if (network_connection_type == NETWORK_CONNECTION_SERVER)
					process_network_race_server_message(machine, &network_incoming_buffer, message, message_data);
				else if (network_connection_type == NETWORK_CONNECTION_CLIENT)
					process_network_race_client_message(machine, &network_incoming_buffer, message, message_data);
				offset += total;
				message_data = 0;
			}
		}
		else if (received == RECEIVED_LOCAL_MESSAGE)
		{
			switch (network_incoming_buffer.header.type)
			{
				case LOCAL_MESSAGE_CRITERIA_CHANGED:
					update_network_race_settings();
					break;
				case LOCAL_MESSAGE_JOINED:
					{
						NETWORK_MACHINE *other;

						add_network_race_machine(get_network_session_server(network_session), 1);
						get_network_role();
						set_local_network_race_machine(add_network_race_machine(get_network_session_local_machine(network_session), 0));
						for (other = get_network_session_first_machine(network_session); other; other = get_network_session_next_machine(network_session, other))
							add_network_race_machine(other, 0);
						update_network_race_settings();
						set_network_client_state(CLIENT_STATE_WAIT_FOR_LOAD_RACE);
					}
					break;
				case LOCAL_MESSAGE_MACHINE_JOINED:
					{
						NETWORK_MACHINE *new_machine = get_network_race_session_machine(*(int *)data);

						add_network_race_machine(new_machine, 0);
						send_network_race_participants(new_machine);
					}
					break;
				case LOCAL_MESSAGE_MACHINE_LEFT:
					{
						NETWORK_RACE_MACHINE *old_machine = get_network_race_machine_from_id(*(int *)data);

						if (old_machine)
							remove_network_race_machine(old_machine);
					}
					break;
				case LOCAL_MESSAGE_SESSION_LOST:
					{
						NETWORK_RACE_MACHINE *local_machine = get_local_network_race_machine();

						if (local_machine)
						{
							if (local_machine->state == RACE_MACHINE_STATE_INGAME)
								gameflow_abort_network_race();
							set_gameflow_disconnected_message_required(1);
						}
						remove_all_network_race_machines();
						leave_network_session(0);
						leave_network_race_session();
						return 0;
					}
				case 19:
				case LOCAL_MESSAGE_SLOTS_CHANGED:
					break;
			}
		}
		received = receive_network_data(network_session, &machine, 0, (char *)&network_incoming_buffer, &packet_size);
	}
	return 1;
}

/* A message to the server. */
// FUNCTION: 0x492290
void process_network_race_server_message(NETWORK_MACHINE *machine, NETWORK_BUFFER *packet, NETWORK_MESSAGE *message, void *data)
{
	int id = message->machine_id;
	int type = message->type;

	switch (type)
	{
		case RACE_MESSAGE_LOAD_RACE:
		case RACE_MESSAGE_START_COUNTDOWN:
		case RACE_MESSAGE_MEMBERS:
		case RACE_MESSAGE_NEGOTIATE_ID:
		case RACE_MESSAGE_START_POSITION:
		case NETWORK_RACE_MESSAGE_LATENCIES:
			break;
		case RACE_MESSAGE_NETWORK_VARIABLES:
			if (network_server_state == SERVER_STATE_WAIT_FOR_CLIENT_INITIAL_DATA || network_server_state == SERVER_STATE_TRANSMIT_VARIABLES)
			{
				unpack_network_variables(message, data);
				update_received_network_variables(id);
			}
			break;
		case RACE_MESSAGE_STATE:
			set_network_race_machine_state(id, *(int *)data);
			break;
		case RACE_MESSAGE_PARTICIPANT:
			{
				NETWORK_RACE_MACHINE *race_machine = get_network_race_machine_from_id(id);
				PARTICIPANT_MESSAGE *participant = data;

				race_machine->car_id = participant->car_id;
				race_machine->livery = participant->livery;
			}
			break;
		case RACE_MESSAGE_PAUSE_RACE:
			{
				NETWORK_RACE_MACHINE *race_machine = get_network_race_machine_from_id(id);
				if (race_machine->car)
				{
					ENTITY *car = race_machine->car;

					if ((*(PHYSICS_CUBE **)((CAR_ENTITY *)car->data)->car_model)->active)
					{
						disable_network_car(car);
						((CAR_ENTITY *)((ENTITY *)race_machine->car)->data)->network_silence_time = 2.0f;
					}
					else
						enable_network_car(car);
				}
			}
			break;
		case NETWORK_RACE_MESSAGE_LAP:
			if (network_race_lap_function_ptr)
			{
				LAP_MESSAGE *lap = data;

				network_race_lap_function_ptr(id, lap->laps_completed, lap->lap_time, lap->race_time, lap->finished);
			}
			break;
	}
}

/* A message to a client. */
// FUNCTION: 0x492390
void process_network_race_client_message(NETWORK_MACHINE *machine, NETWORK_BUFFER *packet, NETWORK_MESSAGE *message, void *data)
{
	int id = message->machine_id;
	int type = message->type;

	switch (type)
	{
		case RACE_MESSAGE_INVALIDATE_PARTICIPANTS:
		case RACE_MESSAGE_MEMBERS:
		case RACE_MESSAGE_NEGOTIATE_ID:
		case NETWORK_RACE_MESSAGE_LAP:
			break;
		case RACE_MESSAGE_NETWORK_VARIABLES:
			if (network_client_state == CLIENT_STATE_WAIT_FOR_SERVER_INITIAL_DATA || network_client_state == CLIENT_STATE_TRANSMIT_VARIABLES)
			{
				unpack_network_variables(message, data);
				update_received_network_variables(id);
			}
			break;
		case RACE_MESSAGE_STATE:
			set_network_race_machine_state(id, *(int *)data);
			break;
		case RACE_MESSAGE_PARTICIPANT:
			{
				NETWORK_RACE_MACHINE *race_machine = get_network_race_machine_from_id(id);
				PARTICIPANT_MESSAGE *participant = data;

				race_machine->car_id = participant->car_id;
				race_machine->livery = participant->livery;
			}
			break;
		case RACE_MESSAGE_START_POSITION:
			get_network_race_machine_from_id(id)->start_position = *(int *)data;
			break;
		case RACE_MESSAGE_LOAD_RACE:
			if (get_ui_error_screen_drawable())
			{
				set_local_network_race_machine_state(RACE_MACHINE_STATE_UI);
				set_network_client_state(CLIENT_STATE_WAIT_FOR_LOAD_RACE);
			}
			else
			{
				set_game_flow_ui_module_state(2);
				initialise_standings();
				set_network_client_state(CLIENT_STATE_LOAD_RACE);
			}
			break;
		case RACE_MESSAGE_START_COUNTDOWN:
			{
				ENTITY *session = get_session_entity();

				if (get_camera_sequence_active(session))
					end_race_intro();
				start_race_from_ui(session);
			}
			break;
		case RACE_MESSAGE_PAUSE_RACE:
			{
				NETWORK_RACE_MACHINE *race_machine = get_network_race_machine_from_id(id);

				if (race_machine->car)
				{
					ENTITY *car = race_machine->car;

					if ((*(PHYSICS_CUBE **)((CAR_ENTITY *)car->data)->car_model)->active)
					{
						disable_network_car(car);
						((CAR_ENTITY *)((ENTITY *)race_machine->car)->data)->network_silence_time = 2.0f;
					}
					else
						enable_network_car(car);
				}
			}
			break;
		case NETWORK_RACE_MESSAGE_LATENCIES:
			if (network_race_player_rankings_callback)
				network_race_player_rankings_callback(data);
			break;
		case NETWORK_RACE_MESSAGE_RESULTS:
			if (network_race_finishing_positions_function)
				network_race_finishing_positions_function(data);
			break;
		case NETWORK_RACE_MESSAGE_FINISHED:
			if (network_race_end_race_callback)
				network_race_end_race_callback();
			break;
	}
}

/* Sends a message to one machine, or to all of them. */
// FUNCTION: 0x4924e0
void send_network_race_message(NETWORK_MACHINE *machine, int type, int id, void *data, int size)
{
	char *buffer = network_outgoing_message;
	int total_size;

	write_network_message_header(type, id, size, network_outgoing_message);
	buffer += sizeof(NETWORK_MESSAGE);
	memcpy(buffer, data, size);
	total_size = size + sizeof(NETWORK_MESSAGE);
	if (machine)
		add_network_machine_message(machine, network_outgoing_message, total_size);
	else
		send_network_message_to_all(network_outgoing_message, total_size);
}

/* Sends the local machine's variables. */
// FUNCTION: 0x492560
void send_network_variables(void)
{
	NETWORK_MESSAGE *message = (NETWORK_MESSAGE *)network_outgoing_message;
	char *buffer = network_outgoing_message;
	int size;
	int total_size;

	write_network_message_header(RACE_MESSAGE_NETWORK_VARIABLES, get_local_network_race_machine()->machine->id, 0, network_outgoing_message);
	buffer += sizeof(NETWORK_MESSAGE);
	size = pack_network_variables(buffer, NETWORK_BUFFER_SIZE - sizeof(NETWORK_MESSAGE));
	message->size = (unsigned char)size;
	total_size = size + sizeof(NETWORK_MESSAGE);
	if (network_connection_type == NETWORK_CONNECTION_SERVER)
		send_network_message_to_state(RACE_MACHINE_STATE_INGAME, network_outgoing_message, total_size);
	else if (network_connection_type == NETWORK_CONNECTION_CLIENT)
		send_network_message_to_all(network_outgoing_message, total_size);
	time_since_last_send = 0.0f;
}

// FUNCTION: 0x4925f0
void write_network_message_header(int type, int id, int size, char *buffer)
{
	NETWORK_MESSAGE message;

	get_local_network_race_machine();
	message.type = type;
	message.machine_id = id;
	message.time = network_race_time;
	message.size = (unsigned char)size;
	memcpy(buffer, &message, sizeof(message));
}

/* The server sends to every other machine in a state, a client only to the server. */
// FUNCTION: 0x492640
void send_network_message_to_state(int state, char *message, int size)
{
	NETWORK_RACE_MACHINE *machine;
	NETWORK_RACE_MACHINE *local_machine = get_local_network_race_machine();
	NETWORK_RACE_MACHINE *server = get_server_network_race_machine();

	if (network_connection_type == NETWORK_CONNECTION_SERVER)
	{
		for (machine = get_first_network_race_machine(); machine; machine = machine->next)
			if (machine->state == state && machine != local_machine)
				add_network_machine_message(machine->machine, message, size);
	}
	else if (network_connection_type == NETWORK_CONNECTION_CLIENT)
	{
		if (server->state == state)
			add_network_machine_message(server->machine, message, size);
	}
}

/* The server passes a client's message on to the others in a state. */
// FUNCTION: 0x4926c0
void pass_on_network_message_to_state(int state, NETWORK_MACHINE *from, char *message, int size)
{
	NETWORK_RACE_MACHINE *machine;
	NETWORK_RACE_MACHINE *server = get_server_network_race_machine();

	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
		if (machine->state == state && machine != server && machine->machine != from)
			add_network_machine_message(machine->machine, message, size);
}

// FUNCTION: 0x492720
void send_network_message_to_all(char *message, int size)
{
	NETWORK_MACHINE *machine;

	if (network_connection_type == NETWORK_CONNECTION_SERVER)
	{
		for (machine = get_network_session_first_machine(network_session); machine; machine = get_network_session_next_machine(network_session, machine))
			add_network_machine_message(machine, message, size);
	}
	else if (network_connection_type == NETWORK_CONNECTION_CLIENT)
	{
		machine = get_network_session_server(network_session);
		if (machine)
			add_network_machine_message(machine, message, size);
	}
}

/* The server passes a client's message on to all the others. */
// FUNCTION: 0x492790
void pass_on_network_message(NETWORK_MACHINE *from, char *message, int size)
{
	NETWORK_MACHINE *server = get_network_session_server(network_session);
	NETWORK_MACHINE *machine;

	for (machine = get_network_session_first_machine(network_session); machine; machine = get_network_session_next_machine(network_session, machine))
		if (machine != from && machine != server)
			add_network_machine_message(machine, message, size);
}

/* Adds a message to what goes to a machine at the end of the frame. */
// FUNCTION: 0x4927f0
void add_network_machine_message(NETWORK_MACHINE *machine, char *message, int size)
{
	if (machine->buffer_used + size > machine->buffer_size)
		return;
	memcpy(machine->buffer + machine->buffer_used, message, size);
	machine->buffer_used += size;
}

// FUNCTION: 0x492850
void flush_network_messages(void)
{
	NETWORK_MACHINE *machine;

	if (network_connection_type == NETWORK_CONNECTION_SERVER)
	{
		for (machine = get_network_session_first_machine(network_session); machine; machine = get_network_session_next_machine(network_session, machine))
			if (machine->buffer_used > 0)
				flush_network_machine_messages(machine);
	}
	else if (network_connection_type == NETWORK_CONNECTION_CLIENT)
	{
		machine = get_network_session_server(network_session);
		if (machine->buffer_used > 0)
			flush_network_machine_messages(machine);
	}
}

// FUNCTION: 0x4928b0
void flush_network_machine_messages(NETWORK_MACHINE *machine)
{
	if (get_network_machine_state(machine) == MACHINE_STATE_LEFT)
	{
		machine->buffer_used = 0;
		return;
	}
	send_network_data(network_session, machine, 0, 0, machine->buffer, machine->buffer_used, 1);
	machine->buffer_used = 0;
}

// FUNCTION: 0x492900
void set_network_car_active(ENTITY *car, int x)
{
	set_rigid_body_active(*(PHYSICS_CUBE **)((CAR_ENTITY *)car->data)->car_model, x);
	((CAR_INSTANCE *)((CAR_ENTITY *)car->data)->instance)->visible = x;
	if (x)
	{
		((CAR_ENTITY *)car->data)->control_type = 3;
		{
			int x1f4 = ((CAR_ENTITY *)car->data)->finished_flag;

			if (x1f4 != -1)
				((CAR_ENTITY *)car->data)->finished_flag = -1;
		}
	}
	else
		((CAR_ENTITY *)car->data)->control_type = 2;
}

// FUNCTION: 0x492970
void set_remote_network_cars_active(int x)
{
	ENTITY *session = get_session_entity();
	ENTITY *car;

	for (car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR); car;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR))
	{
		int id = ((CAR_ENTITY *)car->data)->machine_id;

		if (id != get_local_network_race_machine()->machine->id)
			set_network_car_active(car, x);
	}
}

// FUNCTION: 0x4929e0
void set_network_race_session(NETWORK_SESSION *session)
{
	network_session = session;
}

// FUNCTION: 0x4929f0
NETWORK_SESSION *get_network_race_session(void)
{
	return network_session;
}

// FUNCTION: 0x492a00
void set_network_race_search(NETWORK_SESSION_SEARCH *search)
{
	network_search = search;
}

// FUNCTION: 0x492a10
NETWORK_SESSION_SEARCH *get_network_race_search(void)
{
	return network_search;
}

// FUNCTION: 0x492a20
void set_network_connection_type(int connection_type)
{
	network_connection_type = connection_type;
}

// FUNCTION: 0x492a30
int get_network_connection_type(void)
{
	return network_connection_type;
}

// FUNCTION: 0x492a40
NETWORK_MACHINE *get_network_race_session_machine(int id)
{
	NETWORK_MACHINE *machine;

	for (machine = get_network_session_first_machine(network_session); machine; machine = get_network_session_next_machine(network_session, machine))
		if (id == machine->id)
			return machine;
	return 0;
}

// FUNCTION: 0x492a80
void set_network_client_state(int state)
{
	network_client_state = state;
}

// FUNCTION: 0x492a90
void set_network_server_state(int state)
{
	network_server_state = state;
}

// FUNCTION: 0x492aa0
void set_network_race_lap_function(void (*function)(int id, int laps_completed, float lap_time, float race_time, int finished))
{
	network_race_lap_function_ptr = function;
}

// FUNCTION: 0x492ab0
void set_network_race_finishing_positions_function(void (*function)(RESULTS_MESSAGE *results))
{
	network_race_finishing_positions_function = function;
}

// FUNCTION: 0x492ac0
void set_network_race_player_rankings_function(void (*function)(LATENCIES_MESSAGE *latencies))
{
	network_race_player_rankings_callback = function;
}

// FUNCTION: 0x492ad0
void set_network_race_end_race_function(void (*function)(void))
{
	network_race_end_race_callback = function;
}

// FUNCTION: 0x492ae0
float get_network_race_time(void)
{
	return network_race_time;
}

// FUNCTION: 0x492af0
ENTITY *get_network_race_car(int machine_id)
{
	ENTITY *session = get_session_entity();
	ENTITY *car;

	for (car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR); car;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR))
		if (machine_id == ((CAR_ENTITY *)car->data)->machine_id)
			return car;
	return 0;
}

/* The host changed the settings. */
// FUNCTION: 0x492b50
void update_network_race_settings(void)
{
	RACE_SETUP *setup = get_gameflow_next_race_setup();
	DATABASE_TRACK *track = (DATABASE_TRACK *)(get_linked_list_element_from_id(get_track_database(), get_network_session_criteria(network_session, CRITERIA_TRACK)) + 1);
	NETWORK_RACE_MACHINE *machine;

	set_race_setup_track_name(setup, track->name);
	set_race_setup_number_of_laps(setup, get_network_session_criteria(network_session, CRITERIA_LAPS));
	set_race_setup_gameplay_type(setup, GAME_TYPE_RACING);
	machine = get_local_network_race_machine();
	if (machine)
		set_network_race_machine_car(machine->car_id, machine->livery, machine);
	if (local_network_race_machine_in_state(RACE_MACHINE_STATE_READY))
		set_local_network_race_machine_state(RACE_MACHINE_STATE_UI);
}

// FUNCTION: 0x492be0
void add_network_race_participants(void)
{
	RACE_SETUP *setup = get_gameflow_next_race_setup();
	NETWORK_RACE_MACHINE *machine;
	LINKED_LIST *cars = get_car_database();
	NETWORK_RACE_MACHINE *local_machine = get_local_network_race_machine();

	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)(get_linked_list_element_from_id(cars, machine->car_id) + 1);
		RACE_PARTICIPANT *participant;

		if (machine == local_machine)
			participant = add_race_setup_participant(setup, car->name, 5, 0, 0);
		else
			participant = add_race_setup_participant(setup, car->name, 3, -1, 0);
		set_race_participant_car_livery_type(participant, machine->livery);
		set_race_participant_machine_id(participant, machine->machine->id);
	}
}

/* Gives a machine the first unlocked car of the session's group. */
// FUNCTION: 0x492c70
void set_network_race_machine_default_car(NETWORK_RACE_MACHINE *machine)
{
	int car_group = get_network_session_criteria(get_network_race_session(), CRITERIA_CAR_GROUP);
	LINKED_LIST_ELEMENT *element = get_car_database()->first_element;
	int found = 0;

	while (element)
	{
		DATABASE_CAR *car = ELEMENT_DATA(element);
		int unlocked = get_reward_unlocked(REWARD_TYPE_CAR, car->car_id);

		if (car_group == car->car_group_type && unlocked)
		{
			machine->car_id = car->car_id;
			machine->livery = car->liveries[0].type;
			found = 1;
			break;
		}
		element = element->next;
	}
	if (!found && car_group == 5)
	{
		DATABASE_CAR *car = get_database_car_data("MODEL_T");

		machine->car_id = car->car_id;
		machine->livery = car->liveries[0].type;
	}
	send_local_network_race_participant(0);
}

// FUNCTION: 0x492d20
void set_network_race_machine_car(int car_id, int livery, NETWORK_RACE_MACHINE *machine)
{
	int track_id;
	int car_group;
	LINKED_LIST_ELEMENT *element;

	if (!network_session || !machine)
		return;
	machine->car_id = car_id;
	machine->livery = livery;
	track_id = get_network_session_criteria(network_session, CRITERIA_TRACK);
	car_group = get_network_session_criteria(network_session, CRITERIA_CAR_GROUP);
	element = get_linked_list_element_from_id(get_car_database(), car_id);
	if (element)
	{
		DATABASE_CAR *car = ELEMENT_DATA(element);

		if (car_group == car->car_group_type)
		{
			LINKED_LIST_ELEMENT *track_element = get_linked_list_element_from_id(get_track_database(), track_id);

			if (!track_element)
				return;
			if (check_car_group_valid_track(car->car_group_type, ((DATABASE_TRACK *)(track_element + 1))->track_group_type))
				return;
		}
	}
	set_network_race_machine_default_car(machine);
}

/* Tells a machine, or all of them, which car the local machine has. */
// FUNCTION: 0x492db0
void send_local_network_race_participant(NETWORK_MACHINE *machine)
{
	NETWORK_RACE_MACHINE *local_machine = get_local_network_race_machine();
	PARTICIPANT_MESSAGE participant;

	participant.car_id = local_machine->car_id;
	participant.livery = local_machine->livery;
	send_network_race_message(machine, RACE_MESSAGE_PARTICIPANT, local_machine->machine->id, &participant, sizeof(participant));
}

/* Tells a new machine about the others. */
// FUNCTION: 0x492e00
void send_network_race_participants(NETWORK_MACHINE *new_machine)
{
	NETWORK_RACE_MACHINE *machine;

	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
		if (new_machine != machine->machine)
		{
			PARTICIPANT_MESSAGE participant;

			participant.car_id = machine->car_id;
			participant.livery = machine->livery;
			send_network_race_message(new_machine, RACE_MESSAGE_PARTICIPANT, machine->machine->id, &participant, sizeof(participant));
			send_network_race_message(new_machine, RACE_MESSAGE_STATE, machine->machine->id, &machine->state, sizeof(machine->state));
		}
}

// FUNCTION: 0x492e70
void send_invalidate_network_race_participants(void)
{
	NETWORK_MACHINE *machine;

	for (machine = get_network_session_first_machine(network_session); machine; machine = get_network_session_next_machine(network_session, machine))
	{
		int id = get_local_network_race_machine_id();

		send_network_race_message(machine, RACE_MESSAGE_INVALIDATE_PARTICIPANTS, id, 0, 0);
	}
}

/* Draws the starting positions. */
// FUNCTION: 0x492ec0
void send_network_race_start_positions(void)
{
	int positions[MAXIMUM_RACE_MACHINES] = {0, 1, 2, 3, 4, 5};
	int number = get_number_of_network_race_machines();
	NETWORK_RACE_MACHINE *machine;
	int i;

	for (i = 0; i < number - 1; i++)
	{
		int other;
		int position;

		game_seed = game_seed * 1103515245 + 12345;
		other = ((game_seed >> 16) & 0x7fff) % number;
		position = positions[i];
		positions[i] = positions[other];
		positions[other] = position;
	}
	i = 0;
	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
	{
		machine->start_position = positions[i];
		send_network_race_message(0, RACE_MESSAGE_START_POSITION, machine->machine->id, &machine->start_position, sizeof(machine->start_position));
		i++;
	}
}

/* Tells the clients that are ready to load the race. */
// FUNCTION: 0x492f70
void send_load_network_race(void)
{
	NETWORK_RACE_MACHINE *local_machine;
	NETWORK_RACE_MACHINE *machine;

	get_gameflow_next_race_setup();
	local_machine = get_local_network_race_machine();
	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
		if (machine->state == RACE_MACHINE_STATE_READY && !machine->is_server)
		{
			send_network_race_message(machine->machine, RACE_MESSAGE_LOAD_RACE, local_machine->machine->id, 0, 0);
			set_network_race_machine_received(machine, 1);
		}
}

// FUNCTION: 0x492fd0
void send_start_network_race_countdown(void)
{
	NETWORK_RACE_MACHINE *local_machine;
	NETWORK_RACE_MACHINE *machine;

	get_gameflow_next_race_setup();
	local_machine = get_local_network_race_machine();
	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
		if (machine->state == RACE_MACHINE_STATE_INGAME && !machine->is_server)
			send_network_race_message(machine->machine, RACE_MESSAGE_START_COUNTDOWN, local_machine->machine->id, 0, 0);
}

// FUNCTION: 0x493020
void toggle_network_race_paused(void)
{
	NETWORK_RACE_MACHINE *machine = get_local_network_race_machine();

	if (!machine)
		return;
	network_race_paused = !network_race_paused;
	send_network_race_message(0, RACE_MESSAGE_PAUSE_RACE, machine->machine->id, 0, 0);
}

// FUNCTION: 0x493070
void send_network_race_finished(NETWORK_MACHINE *machine)
{
	int id = get_local_network_race_machine_id();

	send_network_race_message(machine, NETWORK_RACE_MESSAGE_FINISHED, id, 0, 0);
}

/* Makes the local machine and its player, who has the computer's name. */
// FUNCTION: 0x4930a0
void create_local_network_machine(void)
{
	NETWORK_PLAYER *player = create_network_player(get_game_memory_pool(0x17));
	wchar_t name[32];

	network_machine = network_session->server;
	if (!network_machine)
		network_machine = create_network_machine();
	char_to_wchar(name, get_network_player_name_setting());
	set_network_player_name(player, name);
	add_network_machine_player(network_machine, player);
	network_stub_433d50(network_machine, get_unread_network_system_value());
}

// FUNCTION: 0x493120
void destroy_network_race_search(void)
{
	if (!network_search)
		return;
	reset_network_session_search(get_game_memory_pool(0x17), network_search);
	destroy_network_session_search(get_game_memory_pool(0x17), network_search);
	network_search = 0;
}

// FUNCTION: 0x493160
void join_network_race_session(int id)
{
	create_local_network_machine();
	set_network_session_local_machine(network_session, network_machine);
	destroy_network_race_search();
	join_network_session(network_session, id);
}

// FUNCTION: 0x493190
void host_network_race_session(void)
{
	create_local_network_machine();
	set_network_session_local_machine(network_session, network_machine);
	set_network_session_server(network_session, network_machine);
}

// FUNCTION: 0x4931c0
void leave_network_race_session(void)
{
	if (network_session)
	{
		close_network_session();
		network_session = 0;
		network_client_state = CLIENT_STATE_INVALID;
		network_server_state = SERVER_STATE_INVALID;
		network_connection_type = NETWORK_CONNECTION_NONE;
	}
	if (network_machine)
	{
		NETWORK_PLAYER *player = get_network_machine_first_player(network_machine);

		while (player)
		{
			NETWORK_PLAYER *next = get_network_machine_next_player(player);

			remove_network_machine_player(player->machine, player);
			player = next;
		}
		destroy_network_machine(network_machine);
		network_machine = 0;
	}
}