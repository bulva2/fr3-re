/* Microsoft's dinput8.lib (DirectX 9 SDK): DirectInput's data formats for the keyboard, the joystick and the mouse.
   -zc and -nt put the constant tables behind the code, where the original has them. */
// FLAGS: -5r -s -otexanhl+ -of -fp5 -zw -ei -zc -nt=DXCONST

typedef struct
{
	unsigned long data1;
	unsigned short data2;
	unsigned short data3;
	unsigned char data4[8];
} GUID;

typedef struct
{
	GUID *guid;
	unsigned long offset;
	unsigned long type;
	unsigned long flags;
} DIOBJECTDATAFORMAT;

typedef struct
{
	unsigned long size;
	unsigned long object_size;
	unsigned long flags;
	unsigned long data_size;
	unsigned long number_of_objects;
	const DIOBJECTDATAFORMAT *objects;
} DIDATAFORMAT;

#define DIDF_ABSAXIS			1
#define DIDF_RELAXIS			2

#define DIDFT_AXIS				0x00ffff03
#define DIDFT_BUTTON			0x00ffff0c
#define DIDFT_POV				0x00ffff10
#define DIDFT_OPTIONAL			0x80000000

#define DIDOI_ASPECTPOSITION	0x100
#define DIDOI_ASPECTVELOCITY	0x200
#define DIDOI_ASPECTACCEL		0x300
#define DIDOI_ASPECTFORCE		0x400

/* 4, 16 and 64 entries with consecutive offsets */
#define X4(entry, n)			entry(n), entry((n) + 1), entry((n) + 2), entry((n) + 3)
#define X16(entry, n)			X4(entry, n), X4(entry, (n) + 4), X4(entry, (n) + 8), X4(entry, (n) + 12)
#define X64(entry, n)			X16(entry, n), X16(entry, (n) + 16), X16(entry, (n) + 32), X16(entry, (n) + 48)

#define KEY(n)					{ &GUID_Key, n, DIDFT_OPTIONAL | (n) << 8 | 0x0c, 0 }
#define BUTTON(n)				{ 0, n, DIDFT_OPTIONAL | DIDFT_BUTTON, 0 }
#define POV(n)					{ &GUID_POV, n, DIDFT_OPTIONAL | DIDFT_POV, 0 }
#define AXIS(guid, n, aspect)	{ &guid, n, DIDFT_OPTIONAL | DIDFT_AXIS, aspect }

/* The sliders have the same offsets for every aspect, as in Microsoft's own table */
#define AXES(n, aspect) \
	AXIS(GUID_XAxis, n, aspect), AXIS(GUID_YAxis, (n) + 4, aspect), AXIS(GUID_ZAxis, (n) + 8, aspect), \
	AXIS(GUID_RxAxis, (n) + 12, aspect), AXIS(GUID_RyAxis, (n) + 16, aspect), AXIS(GUID_RzAxis, (n) + 20, aspect), \
	AXIS(GUID_Slider, 24, aspect), AXIS(GUID_Slider, 28, aspect)

extern GUID GUID_XAxis, GUID_YAxis, GUID_ZAxis, GUID_RxAxis, GUID_RyAxis, GUID_RzAxis, GUID_Slider, GUID_Key, GUID_POV;

static const DIOBJECTDATAFORMAT keyboard_objects[256] =
{
	X64(KEY, 0), X64(KEY, 64), X64(KEY, 128), X64(KEY, 192)
};

static const DIOBJECTDATAFORMAT joystick_objects[164] =
{
	AXES(0, DIDOI_ASPECTPOSITION),
	POV(32), POV(36), POV(40), POV(44),
	X64(BUTTON, 48), X64(BUTTON, 112),
	AXES(176, DIDOI_ASPECTVELOCITY),
	AXES(208, DIDOI_ASPECTACCEL),
	AXES(240, DIDOI_ASPECTFORCE)
};

static const DIOBJECTDATAFORMAT mouse_objects[7] =
{
	{ &GUID_XAxis, 0, DIDFT_AXIS, 0 },
	{ &GUID_YAxis, 4, DIDFT_AXIS, 0 },
	{ &GUID_ZAxis, 8, DIDFT_OPTIONAL | DIDFT_AXIS, 0 },
	{ 0, 12, DIDFT_BUTTON, 0 },
	{ 0, 13, DIDFT_BUTTON, 0 },
	BUTTON(14),
	BUTTON(15)
};

#pragma data_seg("DXDATA", "DATA")

DIDATAFORMAT c_dfDIKeyboard = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_RELAXIS, 256, 256, keyboard_objects };
DIDATAFORMAT c_dfDIJoystick2 = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_ABSAXIS, 272, 164, joystick_objects };
DIDATAFORMAT c_dfDIMouse = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_RELAXIS, 16, 7, mouse_objects };
