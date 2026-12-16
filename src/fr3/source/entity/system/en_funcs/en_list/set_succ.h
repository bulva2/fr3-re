/* \fr3\source\entity\system\en_funcs\en_list\set_succ.h: the body of set_X_child_succ, shared by every type's
   list file. The original tests for each list type in turn; here links.h does. */
{
	LIST_ENTITY *raw = en->data;

	switch (type)
	{
#define LIST_CASE(list, member) case list: raw->member.child_succ = child_succ; break;
#include "links.h"
#undef LIST_CASE
		default:
#line 331 "\fr3\source\entity/system/en_funcs/en_list/set_succ.h"
			debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
			break;
	}
}
