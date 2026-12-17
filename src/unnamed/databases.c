/* Loading and freeing all the databases (db_*.c). Function names are ours. */

extern void initialise_body_database(void);
extern void deinitialise_body_database(void);
extern void initialise_brake_database(void);
extern void deinitialise_brake_database(void);
extern void initialise_car_database(void);
extern void deinitialise_car_database(void);
extern void initialise_competition_database(void);
extern void deinitialise_competition_database(void);
extern void initialise_car_sound_database(void);
extern void deinitialise_car_sound_database(void);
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
extern void initialise_tyre_database(void);
extern void deinitialise_tyre_database(void);
extern void initialise_setup_database(void);
extern void deinitialise_setup_database(void);
extern void initialise_track_database(void);
extern void deinitialise_track_database(void);
extern void initialise_track_surface_types(void);
extern void initialise_tuning_databases(void);
extern void deinitialise_tuning_databases(void);

// FUNCTION: 0x51de60
void initialise_application_databases(void)
{
	initialise_body_database();
	initialise_brake_database();
	initialise_car_sound_database();
	initialise_control_database();
	initialise_engine_database();
	initialise_gearbox_database();
	initialise_tyre_database();
	initialise_setup_database();
	initialise_material_database();
	initialise_track_database();
	initialise_track_surface_types();
	initialise_gameplay_database();
	initialise_car_database();
	initialise_competition_database();
	initialise_tuning_databases();
}

// FUNCTION: 0x51deb0
void deinitialise_application_databases(void)
{
	deinitialise_tuning_databases();
	deinitialise_car_database();
	deinitialise_gameplay_database();
	deinitialise_track_database();
	deinitialise_material_database();
	deinitialise_competition_database();
	deinitialise_setup_database();
	deinitialise_tyre_database();
	deinitialise_gearbox_database();
	deinitialise_engine_database();
	deinitialise_control_database();
	deinitialise_car_sound_database();
	deinitialise_body_database();
	deinitialise_brake_database();
}
