/* The number of mipmaps a texture can have. Original name and file unknown, names are ours. Original range 0x413ea0-0x413ee2. */

// FUNCTION: 0x413eb0
int get_number_of_mipmaps(int type, int width, int height)
{
	int levels;
	int size;

	switch (type)
	{
		case 4:
			levels = 1;
			break;
		case 1:
		case 2:
		case 3:
			size = width < height ? width : height;
			levels = 0;

			while (size)
			{
				size >>= 1;
				levels++;
			}

			break;
	}

	return levels;
}
