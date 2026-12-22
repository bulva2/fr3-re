/* Original names and file unknown (names are addresses). */

#include <trackdb.h>

typedef struct
{
	char data_0[0x20];
	int data_20;
	char data_24[0x18];
	int data_3c;
} ITEM_469790;

typedef struct
{
	ITEM_469790 *item;
	int data_4;
} ENTRY_469790;

extern void func_4479a0(void *p);
extern void func_447a00(int a, int b);
extern void func_447a60(void);

// FUNCTION: 0x469790
void func_469790(ENTRY_469790 *entries, int count)
{
	int i;

	if (!track_lights.number_of_lights || !track_lights.flare_texture)
		return;
	func_4479a0(track_lights.flare_texture);
	for (i = 0; i < count; i++)
		func_447a00(entries[i].item->data_20, entries[i].item->data_3c);
	func_447a60();
}
