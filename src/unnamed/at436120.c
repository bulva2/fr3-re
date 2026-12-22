/* Original names and file unknown (names are addresses). */

#include <winmain.h>
#include <3drelist.h>

extern int data_58f688;
extern void initialise_3d_clip_system(void);
extern void func_44dde0(void);
extern void func_43f410(void);
extern void func_438310(void);
extern void func_44e0b0(void);
extern void func_44ad50(void);
extern void func_44d6e0(void);
extern void func_45ce10(void);
extern void func_44de20(void);
extern void func_427780(void);
extern void func_428410(void);
extern void func_44add0(void);
void func_436170(void);

// FUNCTION: 0x436120
void func_436120(void)
{
	initialise_3d_clip_system();
	func_44dde0();
	initialise_3d_render_list_system();
	func_43f410();
	func_438310();
	func_44e0b0();
	func_44ad50();
	func_44d6e0();
	func_45ce10();
	data_58f688 = 1;
	add_shutdown_function(func_436170);
}

// FUNCTION: 0x436170
void func_436170(void)
{
	func_44de20();
	func_427780();
	func_428410();
	func_44add0();
}
