/* Object 236: original names and file unknown (names are addresses). */

typedef struct { int type; void *data; } ENTITY;
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
extern void (*data_8c9ba0[])(ENTITY *en, float v);
extern float (*data_8c9c80[])(ENTITY *en);

// FUNCTION: 0x48dcf0
void func_48dcf0(ENTITY *en, float v)
{
	FIELD(en->data, 0x1a4, float) = v;
}

// FUNCTION: 0x48dd10
float func_48dd10(ENTITY *en)
{
	return FIELD(en->data, 0x1a4, float);
}

// FUNCTION: 0x48dd20
void func_48dd20(int i)
{
	data_8c9ba0[i] = func_48dcf0;
	data_8c9c80[i] = func_48dd10;
}
