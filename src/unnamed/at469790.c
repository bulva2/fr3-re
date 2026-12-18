/* Original names and file unknown (names are addresses). */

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

extern int data_897114;
extern void *data_89711c;
extern void func_4479a0(void *p);
extern void func_447a00(int a, int b);
extern void func_447a60(void);

// FUNCTION: 0x469790
void func_469790(ENTRY_469790 *entries, int count)
{
	int i;

	if (!data_897114 || !data_89711c)
		return;
	func_4479a0(data_89711c);
	for (i = 0; i < count; i++)
		func_447a00(entries[i].item->data_20, entries[i].item->data_3c);
	func_447a60();
}
