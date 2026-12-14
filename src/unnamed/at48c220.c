/* Original names and file unknown (names are addresses). */

typedef struct { int type; void *data; } ENTITY;
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
extern void (*data_8c9620[])(ENTITY *en, float v);
extern float (*data_8c94a0[])(ENTITY *en);
extern void (*data_8c9600[])(ENTITY *en, float v);
extern float (*data_8c94c0[])(ENTITY *en);

// FUNCTION: 0x48c220
void func_48c220(ENTITY *en, float v)
{
	FIELD(en->data, 0x11c, float) = v;
}

// FUNCTION: 0x48c240
float func_48c240(ENTITY *en)
{
	return FIELD(en->data, 0x11c, float);
}

// FUNCTION: 0x48c250
void func_48c250(ENTITY *en, float v)
{
	FIELD(en->data, 0x120, float) = v;
}

// FUNCTION: 0x48c270
float func_48c270(ENTITY *en)
{
	return FIELD(en->data, 0x120, float);
}

// FUNCTION: 0x48c280
void func_48c280(int i)
{
	data_8c9620[i] = func_48c220;
	data_8c94a0[i] = func_48c240;
	data_8c9600[i] = func_48c250;
	data_8c94c0[i] = func_48c270;
}
