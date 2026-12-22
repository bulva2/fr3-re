/* Original names and file unknown (names are addresses). */

extern int func_414a90(void);
extern void func_415e80(int a);
extern void reset_clip_statistics(void);
extern void func_414cf0(void);
extern void func_415b30(int a, int b, int c, int d);
extern void func_416680(int a, int b, int c);
extern void func_4166d0(int a, int b);
extern void func_414b10(void);
extern void func_415eb0(int a);
extern void report_clip_statistics(void);

int data_58f394 = 0;

// FUNCTION: 0x428ec0
int func_428ec0(void)
{
	int result = func_414a90();

	if (!result)
		return result;
	func_415e80(1);
	reset_clip_statistics();
	func_414cf0();
	func_415b30(0, 0, 1, 1);
	func_416680(0, 1, 4);
	func_416680(0, 2, 2);
	func_416680(0, 3, 0);
	func_416680(0, 4, 4);
	func_416680(0, 5, 2);
	func_416680(0, 6, 0);
	func_416680(1, 1, 1);
	func_416680(1, 4, 1);
	func_4166d0(0x18, 0);
	func_4166d0(0x16, 3);
	data_58f394 = 1;
	return result;
}

// FUNCTION: 0x428fa0
void func_428fa0(void)
{
	func_414b10();
	func_415eb0(1);
	report_clip_statistics();
	data_58f394 = 0;
}
