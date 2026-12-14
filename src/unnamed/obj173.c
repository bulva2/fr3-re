/* Object 173: the scene background clear and the mobiles' family links. Original range 0x47c600-0x47c856; file name and
   names are ours. */

#include <entity.h>

/* The part of a mobile entity's data with its place in the family. */
typedef struct MOBILE_FAMILY
{
	char unknown_00[0x94];
	ENTITY *parent;
	ENTITY *first_child;
	ENTITY *child_succ;
	ENTITY *child_pred;
} MOBILE_FAMILY;

typedef ENTITY *(*GET_RELATIVE_FUNCTION)(ENTITY *en);

extern GET_RELATIVE_FUNCTION get_child_succ_table_8ca120[];
extern GET_RELATIVE_FUNCTION get_child_pred_table_8ca140[];
extern GET_RELATIVE_FUNCTION get_parent_table_8ca160[];
extern GET_RELATIVE_FUNCTION get_first_child_table_8ca2c0[];

extern float data_73a470;
extern float data_73a474;
extern float data_73a478;
extern float data_73a47c;

extern void func_435ec0(int x);
extern int func_428ec0(void);
extern void func_428fa0(void);
extern void func_4259e0(void);
extern void func_48e730(float *x1, float *y1, float *x2, float *y2);
extern void func_425770(float x1, float y1, float x2, float y2);
extern void func_415b30(int a, int b, int c, int d);
extern void func_48b730(void);
extern void func_48e6d0(float x1, float y1, float x2, float y2);

void (*data_5907f4)(void) = 0;
int data_5907f8 = 0;
int data_5907fc = 0;
int data_590800 = 0;

// FUNCTION: 0x47c600
void func_47c600(void)
{
	float x1;
	float y1;
	float x2;
	float y2;

	func_435ec0(0);
	if (func_428ec0())
	{
		float a;
		float c;
		float b;
		float d;

		func_4259e0();
		func_48e730(&a, &b, &c, &d);
		func_425770(a, b, c, d);
		func_428fa0();
	}
	x1 = data_73a470;
	y1 = data_73a474;
	x2 = data_73a478;
	y2 = data_73a47c;
	func_435ec0(0);
	if (func_428ec0())
	{
		func_415b30(0, 0, 0, 0);
		func_48b730();
		func_428fa0();
	}
	func_48e6d0(x1, y1, x2, y2);
	func_435ec0(0);
	if (data_5907f4)
		data_5907f4();
}

// FUNCTION: 0x47c6d0
void func_47c6d0(int x)
{
	data_590800 = x;
}

// FUNCTION: 0x47c6e0
int func_47c6e0(void)
{
	return data_590800;
}

// FUNCTION: 0x47c6f0
void func_47c6f0(int x)
{
	data_5907f8 = x;
}

// FUNCTION: 0x47c700
void func_47c700(void (*function)(void))
{
	data_5907f4 = function;
}

// FUNCTION: 0x47c710
void unlink_from_parent(ENTITY *en)
{
	ENTITY *parent = get_parent_table_8ca160[en->type](en);
	ENTITY *pred = get_child_pred_table_8ca140[en->type](en);
	ENTITY *succ = get_child_succ_table_8ca120[en->type](en);

	((MOBILE_FAMILY *)en->data)->parent = 0;
	((MOBILE_FAMILY *)en->data)->child_pred = 0;
	((MOBILE_FAMILY *)en->data)->child_succ = 0;
	if (pred)
		((MOBILE_FAMILY *)pred->data)->child_succ = succ;
	else
		((MOBILE_FAMILY *)parent->data)->first_child = succ;
	if (succ)
		((MOBILE_FAMILY *)succ->data)->child_pred = pred;
}

// FUNCTION: 0x47c7c0
void link_to_parent(ENTITY *en, ENTITY *parent, ENTITY *pred)
{
	ENTITY *succ;

	((MOBILE_FAMILY *)en->data)->parent = parent;
	if (!pred)
	{
		succ = get_first_child_table_8ca2c0[parent->type](parent);
		((MOBILE_FAMILY *)parent->data)->first_child = en;
		((MOBILE_FAMILY *)en->data)->child_succ = succ;
		if (succ)
			((MOBILE_FAMILY *)succ->data)->child_pred = en;
	}
	else
	{
		succ = get_child_succ_table_8ca120[pred->type](pred);
		((MOBILE_FAMILY *)en->data)->child_pred = pred;
		((MOBILE_FAMILY *)en->data)->child_succ = succ;
		if (succ)
			((MOBILE_FAMILY *)succ->data)->child_pred = en;
		((MOBILE_FAMILY *)pred->data)->child_succ = en;
	}
}

// FUNCTION: 0x47c840
void func_47c840(int x)
{
	data_5907fc = x;
}

// FUNCTION: 0x47c850
int func_47c850(void)
{
	return data_5907fc;
}
