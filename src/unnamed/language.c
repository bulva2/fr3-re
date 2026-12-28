/* Language selection. The PC build always reports language 7; the second function's 4 is unused by the game.
   Original range 0x40c1c0-0x40c1d6; file name unknown, names are ours. */

int system_language;

// FUNCTION: 0x40c1c0
int initialise_language(void)
{
	system_language = 7;
	return system_language;
}

// FUNCTION: 0x40c1d0
int get_default_language(void)
{
	return 4;
}
