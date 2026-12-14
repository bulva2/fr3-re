/* Object 374: small function(s) at 0x4db550; original names and file unknown (names are addresses). */

#include <entity.h>

extern void func_4d2660(int a);
extern void overload_sound_effect_create_functions(void);
extern void overload_sound_effect_destroy_functions(void);
extern void func_4db7f0(void);
extern void func_4dbf70(void);

// FUNCTION: 0x4db550
void overload_sound_effect_functions(void)
{
	func_4d2660(ENTITY_TYPE_SOUND_EFFECT);
	overload_sound_effect_create_functions();
	overload_sound_effect_destroy_functions();
	func_4db7f0();
	func_4dbf70();
}
