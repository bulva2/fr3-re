/* \fr3\source\entity\system\en_funcs\en_list\set_prnt.h: the body of set_X_parent, shared by every type's
   list file. The original tests for each list type in turn; here links.h does. */
{
	LIST_ENTITY *raw = en->data;

	switch (type)
	{
#define LIST_CASE(list, member) case list: raw->member.parent = parent; break;
#include "links.h"
#undef LIST_CASE
		default:
#line 329 "\fr3\source\entity/system/en_funcs/en_list/set_prnt.h"
			debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
			break;
	}
}
