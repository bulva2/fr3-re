/* Original names and file unknown (names are addresses). */

typedef struct
{
	char unknown[0x50];
	int data_50;
	int data_54;
	int data_58;
	int data_5c;
} INSTANCE_4371A0;

typedef struct
{
	char unknown[0x48];
	int state;
} STATE_58F684;

extern STATE_58F684 *data_58f684;
extern INSTANCE_4371A0 *func_43f430(int object);
extern void func_415b30(int a, int b, int c, int d);
extern void func_416530(int a, int b);
extern void func_437110(void);
extern void func_43fb90(void);
extern void func_4400c0(INSTANCE_4371A0 *instance, float time);
extern void func_448c50(void);
extern void func_449080(void);
extern void func_4490f0(void);

// FUNCTION: 0x4371a0
void func_4371a0(int object)
{
	INSTANCE_4371A0 *instance = func_43f430(object);

	instance->data_50 = 0;
	instance->data_54 = 0;
	instance->data_58 = 0;
	instance->data_5c = 0;
	func_415b30(0, data_58f684->state != 2, 0, 0);
	func_448c50();
	func_416530(0x88, 1);
	func_416530(0x89, 1);
	func_416530(0xa8, 7);
	func_4400c0(instance, 0.0f);
	func_4490f0();
	func_449080();
	func_43fb90();
	func_437110();
	func_415b30(0, data_58f684->state != 2, 1, 1);
}
