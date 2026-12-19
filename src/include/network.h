/* \modules5\network: structures shared by the network files. Header, type and field names are ours. */
#ifndef NETWORK_H
#define NETWORK_H

#include <stddef.h>
#include <list.h>
#include <memalloc.h>

#define PACKET_DATA_SIZE 0x300
#define NO_SLOT 0xfff			/* the packet isn't in a slot: it's sent once and never resent */
#define MAXIMUM_SEQUENCE 256	/* sequence numbers wrap here */

/* read and write the ints in a packet's data */
#define READ_INT(p) ((p) += 4, *(int *)((p) - 4))
#define WRITE_INT(p, value) ((p) += 4, *(int *)((p) - 4) = (value))

typedef struct NETWORK_MACHINE_STRUCT NETWORK_MACHINE;

typedef struct
{
	short family;
	unsigned short port;
	int address;
	int zero[2];
} NETWORK_ADDRESS;

/* one bit for each of the 32 packet slots */
typedef struct
{
	int received;
	int released;
	int sent;
	int acknowledged;
} NETWORK_PACKET_ID;

/* NETWORK_SESSION's role */
enum
{
	NETWORK_ROLE_SERVER = 1,
	NETWORK_ROLE_CLIENT
};

/* the network system's state (net.c func_430980) */
enum
{
	NETWORK_STATE_IDLE = 1,
	NETWORK_STATE_CONNECTED = 5,
	NETWORK_STATE_LEAVING = 7,
	NETWORK_STATE_LEFT
};

/* NETWORK_MACHINE's state */
enum
{
	MACHINE_STATE_NEW = 1,
	MACHINE_STATE_CONNECTED,
	MACHINE_STATE_LEAVING,
	MACHINE_STATE_LEFT
};

/* packet types: what machines send each other, then what net.c tells the local machine */
enum
{
	MESSAGE_MACHINE_LEFT = 1,
	MESSAGE_JOIN_REQUEST,
	MESSAGE_JOIN_ACCEPTED,
	MESSAGE_JOIN_REFUSED,
	MESSAGE_SESSION_CLOSED,
	MESSAGE_MACHINE_JOINED,
	MESSAGE_CRITERIA,
	MESSAGE_SEARCH_REQUEST,
	MESSAGE_SEARCH_REPLY,
	MESSAGE_SLOTS = 14,
	MESSAGE_KEEP_ALIVE,
	LOCAL_MESSAGE_CRITERIA_CHANGED,
	LOCAL_MESSAGE_JOINED,
	LOCAL_MESSAGE_MACHINE_JOINED,
	LOCAL_MESSAGE_MACHINE_LEFT = 20,
	LOCAL_MESSAGE_SESSION_LOST,
	LOCAL_MESSAGE_SLOTS_CHANGED
};

/* what net.c func_430440 received */
enum
{
	RECEIVED_SYSTEM_MESSAGE = 1,
	RECEIVED_MESSAGE,
	RECEIVED_LOCAL_MESSAGE,
	RECEIVED_NOTHING
};

/* netpac.c: 0x18 bytes of header and up to 0x300 of data go over the wire, starting at header */
typedef struct
{
	NETWORK_PACKET_ID id;
	unsigned short system : 1;
	unsigned short slot : 15;
	short length;
	unsigned char type;
	unsigned char sequence;
	signed char sub_sequence;
	signed char count;
} NETWORK_PACKET_HEADER;

typedef struct
{
	LIST_NODE machine_node;
	LIST_NODE pool_node;
	float time;
	int times_sent;
	int resend;
	NETWORK_PACKET_HEADER header;
	char data[PACKET_DATA_SIZE];
} NETWORK_PACKET;

/* object 98; only 4-aligned, or the size would be 0x70 */
#pragma pack(push, 4)
typedef struct
{
	int in_use;
	wchar_t name[16];
	NETWORK_MACHINE *machine;
	__int64 id;
	int x30;
	int x34;
	int x38;
	LIST_NODE session_node;
	int x4c[4];
	LIST_NODE machine_node;
} NETWORK_PLAYER;
#pragma pack(pop)

/* netses.c */
typedef struct
{
	int in_use;
	wchar_t name[16];
	int criteria[10];
	int criteria_changed;
	int x50;
	int open_slots;
	int used_slots;
	int open_private_slots;
	int used_private_slots;
	int role;
	NETWORK_MACHINE *server;
	NETWORK_MACHINE *local_machine;
	int x70;
	int use_address_name;
	int port;
	char address_name[0x100];
	NETWORK_ADDRESS address;
	char x18c[0x100];
	LIST players;
	LIST old_players;
	LIST machines;
	LIST_NODE node;
} NETWORK_SESSION;

/* netmac.c */
typedef struct
{
	int x00[10];
} NETWORK_STATISTICS;

struct NETWORK_MACHINE_STRUCT
{
	int in_use;
	int state;
	int x08;
	float time_since_sent;
	float time_since_received;
	NETWORK_STATISTICS statistics;
	NETWORK_STATISTICS statistics_history[5];
	int id;
	int next_sequence;
	int expected_sequence;
	int expected_sub_sequence;
	int is_server;
	int socket;
	int search_socket;
	int reply_socket;
	NETWORK_ADDRESS address;
	NETWORK_ADDRESS search_address;
	NETWORK_PACKET_ID packet_id;
	NETWORK_PACKET *sent_packets[32];
	NETWORK_PACKET *received_packets[32];
	int x254[8];
	int buffer_size;
	int buffer_used;
	char *buffer;
	NETWORK_MACHINE *server;
	int number_of_players;
	LIST unsent_packets;
	LIST ordered_packets;
	LIST unordered_packets;
	LIST local_packets;
	LIST players;
	LIST_NODE node;
};

/* pc\netmat.c */
typedef struct
{
	int state;
	int criteria[10];
	int use_address_name;
	char address_name[0x100];
	int receive_socket;
	int send_socket;
	NETWORK_ADDRESS receive_address;
	NETWORK_ADDRESS broadcast_address;
	float time;
	LIST sessions;
	LIST_NODE node;
} NETWORK_SESSION_SEARCH;

/* netdata.c: what is sent about the machines and players of a session */
#define MAXIMUM_PLAYERS 4
#define MAXIMUM_MACHINES 8

/* 0x28 bytes */
typedef struct
{
	int id;
	int x34;
	wchar_t name[16];
} PLAYER_DATA;

/* 0xac bytes */
typedef struct
{
	int x00;
	int id;
	int number_of_players;
	PLAYER_DATA players[MAXIMUM_PLAYERS];
} MACHINE_DATA;

/* 0x568 bytes */
typedef struct
{
	MACHINE_DATA machines[MAXIMUM_MACHINES];
	int number_of_machines;
	int id;
} SESSION_DATA;

/* net.c */
extern MEMORY_POOL network_memory_pool;
extern int func_430200(void);
extern NETWORK_SESSION *func_430210(void);

/* netses.c */
extern void func_431b90(void);
extern void func_431bf0(NETWORK_SESSION *session);
extern NETWORK_SESSION *func_431c70(void);
extern int func_431d30(NETWORK_SESSION *session);
extern NETWORK_MACHINE *func_431e10(NETWORK_SESSION *session);
extern NETWORK_MACHINE *func_431e30(NETWORK_SESSION *session, int id);
extern void func_431e60(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern void func_431e90(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern void func_431eb0(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int private_slot);
extern void func_431f40(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern NETWORK_MACHINE *func_431ff0(NETWORK_SESSION *session);
extern NETWORK_MACHINE *func_432010(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern void func_432130(NETWORK_SESSION *session);
extern void func_4321b0(NETWORK_SESSION *session);
extern int func_432250(NETWORK_SESSION *session, void *data);
extern int func_432280(NETWORK_SESSION *session, const void *data);

/* netmac.c */
extern NETWORK_MACHINE *func_432330(void);
extern void func_432460(NETWORK_MACHINE *machine);
extern void func_4324a0(NETWORK_MACHINE *machine, float time);
extern NETWORK_PLAYER *func_432610(NETWORK_MACHINE *machine);
extern NETWORK_PLAYER *func_432630(NETWORK_PLAYER *player);
extern void func_432650(NETWORK_MACHINE *machine, NETWORK_PLAYER *player);
extern void func_432680(NETWORK_MACHINE *machine, NETWORK_PLAYER *player);
extern int func_4326a0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
extern NETWORK_PACKET *func_4326e0(NETWORK_MACHINE *machine, int sequence, int sub_sequence);
extern void func_432720(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
extern void func_4327b0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
extern int func_432840(NETWORK_MACHINE *machine);
extern void func_432850(NETWORK_MACHINE *machine, int state);
extern void func_432a20(NETWORK_MACHINE *machine, int sequence, int sub_sequence);

/* netplayer.c */
extern void func_432cf0(void);
extern NETWORK_PLAYER *func_432d80(MEMORY_POOL pool);

/* netpac.c */
extern void func_432e00(void);
extern void func_432e90(void);
extern NETWORK_PACKET *func_432ec0(void);
extern void func_432f20(NETWORK_PACKET *packet);

/* pc\netsys.c */
extern int func_432fa0(NETWORK_SESSION *session);
extern int func_432fb0(void);
extern void func_433180(void);
extern void func_433190(NETWORK_MACHINE *machine);
extern NETWORK_MACHINE *func_4331e0(NETWORK_MACHINE *machine, int port, int unused);
extern NETWORK_MACHINE *func_433340(const char *address_name, NETWORK_ADDRESS *server_address, int port);
extern int func_433550(NETWORK_SESSION_SEARCH *search);
extern void func_4336c0(NETWORK_SESSION_SEARCH *search);
extern int func_430980(void);
extern void func_433e60(NETWORK_SESSION_SEARCH *search, int index, int value);
extern void func_433e80(NETWORK_SESSION_SEARCH *search);
extern int func_433f30(NETWORK_SESSION_SEARCH *search);
extern int func_433f40(NETWORK_SESSION_SEARCH *search);
extern NETWORK_MACHINE *func_433720(NETWORK_MACHINE *server, NETWORK_PACKET *packet);
extern int func_433820(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
extern int func_433860(int socket, NETWORK_PACKET *packet, NETWORK_ADDRESS *address);
extern void func_4338c0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
extern void func_433980(NETWORK_SESSION *session, NETWORK_MACHINE *machine);

/* objects 101 and 102 */
extern int func_433be0(NETWORK_SESSION *session);
extern int func_433c00(NETWORK_MACHINE *machine);

/* pc\netmat.c */
extern void func_433fe0(NETWORK_SESSION_SEARCH *search);
extern void func_434000(NETWORK_SESSION_SEARCH *search);
extern void func_434020(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session);
extern void func_434050(float time);

/* netdata.c */
extern MACHINE_DATA *func_4342b0(NETWORK_MACHINE *machine);
extern SESSION_DATA *func_434330(NETWORK_SESSION *session, int id);
extern void func_4343c0(NETWORK_MACHINE *machine, void *void_data);
extern void func_434450(NETWORK_SESSION *session, void *void_data);
extern void func_434500(NETWORK_MACHINE *machine, MACHINE_DATA *data);

#endif
