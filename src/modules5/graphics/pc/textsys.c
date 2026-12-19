/* \modules5\graphics\pc\textsys.c: texture format selection for the card. */

#include <string.h>
#include <debug.h>

typedef struct TEXSYS_DEVICE TEXSYS_DEVICE;

typedef struct
{
	void (*unknown[10])(void);
	int (__stdcall *method_28)(TEXSYS_DEVICE *device, int a, int b, int c, int d, int e, int f);
} TEXSYS_VTABLE;

struct TEXSYS_DEVICE
{
	TEXSYS_VTABLE *vtable;
};

extern int data_5b3738;
extern int data_5b3734;
extern int data_5b36dc;
extern TEXSYS_DEVICE *data_5b36f0;

extern void FUN_0041b430(void);
extern void *func_417f90(void);
extern void *FUN_00425160(int a, int b, int c, int d, int e, int f);
extern void func_417f70(void *p);
extern int FUN_00417dc0(void *p, int flag);
extern int func_417fa0(void *p);
extern char *func_417fb0(void *p);
extern int func_417d80(void *p);
extern void FUN_00417f10(void *p, int flag);

int textsys_state_11;
int textsys_state_10;
int textsys_state_12;
int textsys_state_0;
int textsys_state_1;
int textsys_state_2;
int textsys_state_3;
int textsys_state_4;
int textsys_state_5;
int textsys_state_6;
int textsys_state_7;
int textsys_state_8;
int textsys_state_9;

// FUNCTION: 0x423d60
int FUN_00423d60(void)
{
	void *context;
	int stride;
	int stride2;
	int i;

	textsys_state_3 = data_5b3738;
	textsys_state_12 = 0;
	textsys_state_5 = 0x1a;
	textsys_state_9 = 0x16;
	if (data_5b36f0->vtable->method_28(data_5b36f0, data_5b36dc, 1, data_5b3734, 0, 3, 0x16) < 0)
	{
		textsys_state_9 = 0x17;
		if (data_5b36f0->vtable->method_28(data_5b36f0, data_5b36dc, 1, data_5b3734, 0, 3, 0x17) < 0)
			textsys_state_9 = data_5b3738;
	}
	switch (data_5b3738)
	{
		case 0x14:
		case 0x15:
		case 0x16:
			textsys_state_0 = 0x16;
			textsys_state_4 = 0x16;
			textsys_state_1 = 0x19;
			textsys_state_2 = 0x15;
			textsys_state_6 = 0x15;
			textsys_state_7 = 0x15;
			textsys_state_8 = 0x15;
			break;
		default:
			textsys_state_0 = 0x17;
			textsys_state_4 = 0x17;
			textsys_state_1 = 0x19;
			textsys_state_2 = 0x1a;
			textsys_state_6 = 0x17;
			textsys_state_7 = 0x15;
			textsys_state_8 = 0x15;
			break;
	}
	FUN_0041b430();
	context = func_417f90();
	textsys_state_11 = (int)FUN_00425160(8, 8, 1, 1, 0, 0);
	*(unsigned char *)(textsys_state_11 + 0xb) &= 0x87;
	func_417f70((void *)textsys_state_11);
	if (FUN_00417dc0((void *)textsys_state_11, 0))
	{
		char *pixels = func_417fb0((void *)textsys_state_11);
		int height;

		stride = func_417fa0((void *)textsys_state_11);
		height = func_417d80((void *)textsys_state_11) * 8;

		for (i = 0; i < 8; i++)
		{
			memset(pixels, 0xff, height);
			pixels += stride;
		}
		FUN_00417f10((void *)textsys_state_11, 0);
	}
	textsys_state_10 = (int)FUN_00425160(8, 8, 1, 1, 0, 0);
	*(unsigned char *)(textsys_state_10 + 0xb) &= 0x87;
	func_417f70((void *)textsys_state_10);
	if (FUN_00417dc0((void *)textsys_state_10, 0))
	{
		char *pixels2 = func_417fb0((void *)textsys_state_10);
		int height2;

		stride2 = func_417fa0((void *)textsys_state_10);
		height2 = func_417d80((void *)textsys_state_10) * 8;

		for (i = 0; i < 8; i++)
		{
			memset(pixels2, 0, height2);
			pixels2 += stride2;
		}
		FUN_00417f10((void *)textsys_state_10, 0);
	}
	func_417f70(context);
	return 1;
}

// FUNCTION: 0x423fe0
int func_423fe0(void)
{
	int i;

	if (FUN_00423d60())
	{
		for (i = 1; i < 11; i++)
			;
		return 1;
	}
#line 243 "\modules5\graphics\pc\textsys.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to find a suitable texture format on this card!");
	return 0;
}

// FUNCTION: 0x424030
int FUN_00424030(int *p)
{
	if (p)
		return p[7];
	return p;
}
