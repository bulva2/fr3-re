/* Object 484: small function(s) at 0x4f06e0; original names and file unknown (names are addresses). */

extern void overload_gameplay_create_functions(void);
extern void overload_gameplay_destroy_functions(void);
extern void overload_gameplay_list_functions(void);
extern void overload_gameplay_update_functions(void);

// FUNCTION: 0x4f06e0
void overload_gameplay_functions(void)
{
	overload_gameplay_create_functions();
	overload_gameplay_destroy_functions();
	overload_gameplay_list_functions();
	overload_gameplay_update_functions();
}
