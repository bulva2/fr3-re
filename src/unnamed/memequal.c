/* Byte-by-byte equality test of two buffers: 1 if the first `length` bytes are the same, else 0. Unreferenced.
   Original range 0x40c760-0x40c787; file and function names are ours. */

// FUNCTION: 0x40c760
int memory_equal(const char *a, const char *b, int length)
{
	int loop;

	for (loop = 0; loop < length; loop++)
	{
		if (a[loop] != b[loop])
			return 0;
	}

	return 1;
}
