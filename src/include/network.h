/* \modules5\network: structures shared by the network files. Header, type and field names are ours. */
#ifndef NETWORK_H
#define NETWORK_H

#include <stddef.h>
#include <list.h>

typedef struct NETWORK_MACHINE_STRUCT NETWORK_MACHINE;

typedef struct
{
	short family;
	unsigned short port;
	int address;
	int zero[2];
} NETWORK_ADDRESS;

typedef struct
{
	int x00[4];
} NETWORK_PACKET_ID;

/* netpac.c: 0x18 bytes of header and up to 0x300 of data go over the wire, starting at header */
typedef struct
{
	NETWORK_PACKET_ID x00;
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
	char data[0x300];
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
	int x4c;
	int x50;
	int x54;
	int x58;
	int x5c;
	int x60;
	int x64;
	NETWORK_MACHINE *x68;
	NETWORK_MACHINE *x6c;
	int x70;
	int x74;
	int x78;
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
	float x0c;
	float x10;
	NETWORK_STATISTICS statistics;
	NETWORK_STATISTICS statistics_history[5];
	int id;
	int x108;
	int x10c;
	int x110;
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
	LIST x288;
	LIST x294;
	LIST x2a0;
	LIST x2ac;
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

/* net.c */
extern int data_58f654;
extern int func_430200(void);

extern NETWORK_SESSION *func_430210(void);

/* netses.c */
extern void func_431bf0(NETWORK_SESSION *session);
extern NETWORK_MACHINE *func_431ff0(NETWORK_SESSION *session);
extern NETWORK_MACHINE *func_432010(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern NETWORK_SESSION *func_431c70(void);

/* netmac.c */
extern NETWORK_MACHINE *func_432330(void);
extern void func_432460(NETWORK_MACHINE *machine);
extern NETWORK_PLAYER *func_432610(NETWORK_MACHINE *machine);
extern NETWORK_PLAYER *func_432630(NETWORK_PLAYER *player);
extern void func_432680(NETWORK_MACHINE *machine, NETWORK_PLAYER *player);
extern void func_432850(NETWORK_MACHINE *machine, int state);
extern void func_432720(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
extern void func_4327b0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);

/* netpac.c */
extern NETWORK_PACKET *func_432ec0(void);
extern void func_432f20(NETWORK_PACKET *packet);

/* pc\netsys.c */
extern int func_432fa0(NETWORK_SESSION *session);
extern void func_433190(NETWORK_MACHINE *machine);
extern int func_433550(NETWORK_SESSION_SEARCH *search);
extern void func_4336c0(NETWORK_SESSION_SEARCH *search);
extern void func_4338c0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
extern int func_433860(int socket, NETWORK_PACKET *packet, NETWORK_ADDRESS *address);

/* object 102 */
extern int func_433c00(NETWORK_MACHINE *machine);

/* object 101 */
extern int func_433be0(NETWORK_SESSION *session);

/* pc\netmat.c */
extern void func_433fe0(NETWORK_SESSION_SEARCH *search);
extern void func_434000(NETWORK_SESSION_SEARCH *search);
extern void func_434020(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session);

#endif
