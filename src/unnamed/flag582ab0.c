/* Object 2 (0x401180-0x401186): a single setter, padded with zeros on both sides, so a file of its own.
   0x582ab0 is read all over the game; its meaning and the file's name are not known yet. */

int data_582ab0 = 0; /* initialised: it sits in _DATA, right before memalloc.c's */

// FUNCTION: 0x401180
void set_582ab0(int value)
{
	data_582ab0 = value;
}
