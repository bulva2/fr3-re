/* Object 98: the network players (between \modules5\network\netmac.c and netpac.c); original names and file unknown.
   The compiler multiplies by 0x6c with imul or shifts depending on the length of the file name: 5-8 letters give shifts. */

#include <string.h>
#include <network.h>
#include <safestr.h>
#include <math.h>

NETWORK_PLAYER network_players[16];

// FUNCTION: 0x432cf0
void initialise_network_players(void)
{
	int i;

	memset(network_players, 0, sizeof(network_players));

	for (i = 0; i < 16; i++)
	{
		initialise_list_node(&network_players[i].session_node, &network_players[i]);
		initialise_list_node(&network_players[i].machine_node, &network_players[i]);
	}
}

// FUNCTION: 0x432d50
NETWORK_PLAYER *get_unused_network_player(void)
{
	int i;

	for (i = 0; i < 16; i++)
		if (!network_players[i].in_use)
			return &network_players[i];

	return 0;
}

// FUNCTION: 0x432d80
NETWORK_PLAYER *create_network_player(MEMORY_POOL pool)
{
	NETWORK_PLAYER *player = get_unused_network_player();

	player->in_use = 1;
	return player;
}

// FUNCTION: 0x432d90
void set_network_player_name(NETWORK_PLAYER *player, const wchar_t *name)
{
	safe_wcscpy(player->name, 16, name);
}

// FUNCTION: 0x432db0
void set_network_player_id(NETWORK_PLAYER *player, __int64 id)
{
	player->id = id;
}

// FUNCTION: 0x432dc0
void set_network_player_unread_value(NETWORK_PLAYER *player, int x30)
{
	player->unread_value = x30;
}

// FUNCTION: 0x432dd0
NETWORK_MACHINE *get_network_player_machine(NETWORK_PLAYER *player)
{
	return player->machine;
}

// FUNCTION: 0x432de0
int get_number_of_unused_network_players(void)
{
	int i;
	int count = 0;

	for (i = 0; i < 16; i++)
		if (!network_players[i].in_use)
			count++;

	return count;
}
