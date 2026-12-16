/* Object 425: small function(s) at 0x4eb280; original names and file unknown (names are addresses). */

extern void overload_sector_create_functions(void);
extern void overload_sector_destroy_functions(void);
extern void overload_sector_list_functions(void);

// FUNCTION: 0x4eb280
void overload_sector_functions(void)
{
	overload_sector_create_functions();
	overload_sector_destroy_functions();
	overload_sector_list_functions();
}
