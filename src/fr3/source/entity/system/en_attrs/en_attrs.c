/* \fr3\source\entity\system\en_attrs\en_attrs.c: attributes given to an entity when it is created, as (attribute, values...)
   lists. Names from FR2. */

#include <debug.h>
#include <entity.h>

typedef enum
{
	ENTITY_ATTR_INVALID,
	ENTITY_ATTR_CHILD_PRED,
	ENTITY_ATTR_END,
	ENTITY_ATTR_FIRST_CHILD,
	ENTITY_ATTR_PARENT,
	NUM_ENTITY_ATTRS
} ENTITY_ATTRIBUTES;

char *entity_attribute_database[NUM_ENTITY_ATTRS] =
{
	"ENTITY_ATTR_INVALID",
	"ENTITY_ATTR_CHILD_PRED",
	"ENTITY_ATTR_END",
	"ENTITY_ATTR_FIRST_CHILD",
	"ENTITY_ATTR_PARENT"
};

// FUNCTION: 0x4ed5d0
void set_entity_attributes(ENTITY *en, char *pargs)
{
	ENTITY *child;

	while (1)
	{
		ENTITY_ATTRIBUTES attr = *(ENTITY_ATTRIBUTES *)pargs;

		pargs += sizeof(ENTITY_ATTRIBUTES);
		switch (attr)
		{
			case ENTITY_ATTR_CHILD_PRED:
			{
				LIST_TYPES type = *(LIST_TYPES *)pargs;

				pargs += sizeof(LIST_TYPES);
				child = *(ENTITY **)pargs;
				pargs += sizeof(ENTITY *);
				fn_set_entity_child_pred[en->type][type](en, type, child);
				break;
			}
			case ENTITY_ATTR_END:
				return;
			case ENTITY_ATTR_FIRST_CHILD:
			{
				LIST_TYPES type = *(LIST_TYPES *)pargs;

				pargs += sizeof(LIST_TYPES);
				child = *(ENTITY **)pargs;
				pargs += sizeof(ENTITY *);
				fn_set_entity_first_child[en->type][type](en, type, child);
				break;
			}
			case ENTITY_ATTR_PARENT:
			{
				LIST_TYPES type = *(LIST_TYPES *)pargs;

				pargs += sizeof(LIST_TYPES);
				child = *(ENTITY **)pargs;
				pargs += sizeof(ENTITY *);
				fn_set_entity_parent[en->type][type](en, type, child);
				break;
			}
			default:
#line 128 "\fr3\source\entity\system\en_attrs\en_attrs.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid entity attribute = %d", attr);
				break;
		}
	}
}

// FUNCTION: 0x4ed6a0
void set_entity_attribute_values(ENTITY *en, ...)
{
	set_entity_attributes(en, (char *)(&en + 1));
}
