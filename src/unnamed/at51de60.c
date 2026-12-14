/* calls one function in each database object (db_*.c) in turn. */

extern void func_51df00(void);
extern void func_51e660(void);
extern void initialise_brake_database(void);
extern void deinitialise_brake_database(void);
extern void func_51f090(void);
extern void func_51f830(void);
extern void initialise_competition_database(void);
extern void deinitialise_competition_database(void);
extern void func_5200b0(void);
extern void func_520350(void);
extern void initialise_control_database(void);
extern void deinitialise_control_database(void);
extern void initialise_engine_database(void);
extern void deinitialise_engine_database(void);
extern void initialise_gameplay_database(void);
extern void deinitialise_gameplay_database(void);
extern void initialise_gearbox_database(void);
extern void deinitialise_gearbox_database(void);
extern void initialise_material_database(void);
extern void deinitialise_material_database(void);
extern void func_521e50(void);
extern void func_5223e0(void);
extern void func_522760(void);
extern void func_522d10(void);
extern void initialise_track_database(void);
extern void deinitialise_track_database(void);
extern void initialise_track_surface_types(void);
extern void initialise_tuning_databases(void);
extern void deinitialise_tuning_databases(void);

// FUNCTION: 0x51de60
void func_51de60(void)
{
	func_51df00();
	initialise_brake_database();
	func_5200b0();
	initialise_control_database();
	initialise_engine_database();
	initialise_gearbox_database();
	func_521e50();
	func_522760();
	initialise_material_database();
	initialise_track_database();
	initialise_track_surface_types();
	initialise_gameplay_database();
	func_51f090();
	initialise_competition_database();
	initialise_tuning_databases();
}

// FUNCTION: 0x51deb0
void func_51deb0(void)
{
	deinitialise_tuning_databases();
	func_51f830();
	deinitialise_gameplay_database();
	deinitialise_track_database();
	deinitialise_material_database();
	deinitialise_competition_database();
	func_522d10();
	func_5223e0();
	deinitialise_gearbox_database();
	deinitialise_engine_database();
	deinitialise_control_database();
	func_520350();
	func_51e660();
	deinitialise_brake_database();
}
