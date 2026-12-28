/* \fr3\source\entity\people\driver\driver.c. Names are FR2's. */

#include <entity.h>
#include <ent_data.h>
#include <driver.h>

struct PARTICIPANT_STRUCT
{
	char data_0[0x54];
	int data_54;
	int data_58;
};

// FUNCTION: 0x4e60d0
ENTITY *create_driver_entity(ENTITY *team, int player_index, PARTICIPANT *participant)
{
	ENTITY *driver = create_entity(ENTITY_TYPE_DRIVER, ENTITY_ATTR_PARENT, LIST_TYPE_DRIVER, team, ENTITY_ATTR_END);

	((DRIVER_ENTITY *)driver->data)->player_index = player_index;
	((DRIVER_ENTITY *)driver->data)->participant_index = participant->data_58;
	((DRIVER_ENTITY *)driver->data)->competition_points = participant->data_54;
	return driver;
}

// FUNCTION: 0x4e6100
void destroy_driver_entities(void)
{
	ENTITY *world = get_world_entity();
	ENTITY *team = fn_get_entity_first_child[world->type][LIST_TYPE_TEAM](world, LIST_TYPE_TEAM);

	while (team)
	{
		ENTITY *driver = fn_get_entity_first_child[team->type][LIST_TYPE_DRIVER](team, LIST_TYPE_DRIVER);

		while (driver)
		{
			ENTITY *destroy_driver = driver;

			driver = fn_get_entity_child_succ[driver->type][LIST_TYPE_DRIVER](driver, LIST_TYPE_DRIVER);
			destroy_entity(destroy_driver);
		}

		team = fn_get_entity_child_succ[team->type][LIST_TYPE_TEAM](team, LIST_TYPE_TEAM);
	}
}
