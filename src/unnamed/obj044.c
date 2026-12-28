/* Object 44: original names and file unknown (names are addresses). */

int loading_screen_displayed = 0;
extern void flip_screen(void);

// FUNCTION: 0x40f350
int begin_loading_screen_display(int (*fn)(void))
{
	loading_screen_displayed = 1;
	fn();
	flip_screen();
	fn();
	flip_screen();
	return 1;
}

// FUNCTION: 0x40f380
int end_loading_screen_display(void)
{
	loading_screen_displayed = 0;
	return 1;
}

// FUNCTION: 0x40f390
int get_loading_screen_displayed(void)
{
	return loading_screen_displayed;
}
