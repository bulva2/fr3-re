/* \fr3\source\entity\system\en_funcs\en_list\get_root.h: the body of get_X_root_data, shared by every type's
   list file. The original tests for each list type in turn; here roots.h does. */
{
	LIST_ENTITY *raw = en->data;

	switch (type)
	{
#define LIST_CASE(list, member) case list: return &raw->member;
#include "roots.h"
#undef LIST_CASE
		default:
#line 323 "\fr3\source\entity/system/en_funcs/en_list/get_root.h"
			debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
			return 0;
	}
}
