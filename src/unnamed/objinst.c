/* Original names and file unknown (names are addresses): a pool of 3D object instances. */

#include <vector.h>

#define MAX_OBJECT_INSTANCES 2000

typedef struct
{
	int data_0;
	int object;
	char data_8[0x8];
	VIEWPOINT viewpoint;
	char data_50[0x10];
	float scale_x;
	float scale_y;
	float scale_z;
	float data_6c;
	unsigned int flag_0 : 1;
	unsigned int flags_1 : 3;
	unsigned int flags_4 : 28;
	char data_74[0x4];
	int data_78;
	int data_7c;
	int data_80;
	char data_84[0xc];
} OBJECT_INSTANCE;

extern int func_4386b0(int object);
extern void func_42a2a0(VIEWPOINT *result, float a, float b, float c, float d, float e, float f);

OBJECT_INSTANCE object_instances[MAX_OBJECT_INSTANCES];
int number_of_object_instances;

// FUNCTION: 0x43f410
void func_43f410(void)
{
	number_of_object_instances = 0;
}

// FUNCTION: 0x43f420
void func_43f420(void)
{
	number_of_object_instances = 0;
}

// FUNCTION: 0x43f430
OBJECT_INSTANCE *func_43f430(int object)
{
	OBJECT_INSTANCE *instance = 0;

	if (number_of_object_instances < MAX_OBJECT_INSTANCES)
	{
		instance = &object_instances[number_of_object_instances];
		number_of_object_instances++;
		func_4386b0(object);
		func_42a2a0(&instance->viewpoint, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		instance->data_0 = 0;
		instance->data_78 = 0;
		instance->scale_x = 1.0f;
		instance->scale_y = 1.0f;
		instance->scale_z = 1.0f;
		instance->data_6c = 0;
		instance->data_7c = 0;
		instance->data_80 = 0;
		instance->object = object;
		instance->flags_1 = 0;
	}
	return instance;
}
