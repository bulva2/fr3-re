/* Object 470: small function(s) at 0x4ef0e0; original names and file unknown (names are addresses). */

extern void overload_track_create_functions(void);
extern void overload_track_destroy_functions(void);
extern void overload_track_list_functions(void);
extern void overload_track_update_functions(void);

// FUNCTION: 0x4ef0e0
void overload_track_functions(void)
{
	overload_track_create_functions();
	overload_track_destroy_functions();
	overload_track_list_functions();
	overload_track_update_functions();
}
