/* Object 374: small function(s) at 0x4db550; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_sound_effect_create_functions(void);
extern void overload_sound_effect_destroy_functions(void);
extern void overload_sound_effect_list_functions(void);
extern void overload_sound_effect_update_functions(void);

// FUNCTION: 0x4db550
void overload_sound_effect_functions(void)
{
	overload_mobile_entity_list_functions(ENTITY_TYPE_SOUND_EFFECT);
	overload_sound_effect_create_functions();
	overload_sound_effect_destroy_functions();
	overload_sound_effect_list_functions();
	overload_sound_effect_update_functions();
}
