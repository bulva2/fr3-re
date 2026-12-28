/* Big-endian values and chunk names of IFF files (LightWave objects, ILBM pictures), read from a file or from memory or
   written to a file. Original range 0x42f330-0x42f8ae; file name unknown, names are ours. */

#include <stdio.h>
#include <string.h>
#include <files.h>

enum
{
	IFF_UNKNOWN, IFF_FORM, IFF_LWOB, IFF_LWO2, IFF_PNTS, IFF_SRFS, IFF_POLS, IFF_SURF, IFF_COLR, IFF_DIFF,
	IFF_SMAN, IFF_FLAG, IFF_TFLG, IFF_TSIZ, IFF_TIMG, IFF_TCTR, IFF_TWRP, IFF_TFP0, IFF_TFP1, IFF_CTEX,
	IFF_ILBM, IFF_PBM, IFF_BMHD, IFF_CMAP, IFF_BODY, IFF_VDIF, IFF_TRAN, IFF_TREF, IFF_TAAS, IFF_LUMI,
	IFF_SPEC, IFF_IMSQ, IFF_REFL, IFF_EDGE, IFF_DTEX, IFF_STEX, IFF_RTEX, IFF_TTEX, IFF_LTEX, IFF_BTEX,
	IFF_VSPC, IFF_FACE, IFF_CURV, IFF_PACH, IFF_TAGS, IFF_PTAG, IFF_CLIP, IFF_STIL, IFF_ISEQ, IFF_BLOK,
	IFF_IMAP, IFF_CHAN, IFF_TMAP, IFF_CNTR, IFF_SIZE, IFF_ROTA, IFF_PROJ, IFF_AXIS, IFF_IMAG, IFF_WRAP,
	IFF_WRPW, IFF_WRPH, IFF_AAST, IFF_PIXB, IFF_TRNL, IFF_BUMP, IFF_ENAB, IFF_VMAP, IFF_TXUV, IFF_RGBA
};

typedef struct
{
	char *name;
	int id;
} IFF_CHUNK_NAME;

int get_iff_chunk_id_from_name(char *name);

IFF_CHUNK_NAME iff_chunk_names[] =
{
	{ "FORM", IFF_FORM },
	{ "LWOB", IFF_LWOB },
	{ "LWO2", IFF_LWO2 },
	{ "PNTS", IFF_PNTS },
	{ "SRFS", IFF_SRFS },
	{ "POLS", IFF_POLS },
	{ "SURF", IFF_SURF },
	{ "COLR", IFF_COLR },
	{ "FLAG", IFF_FLAG },
	{ "DIFF", IFF_DIFF },
	{ "SMAN", IFF_SMAN },
	{ "TFLG", IFF_TFLG },
	{ "TSIZ", IFF_TSIZ },
	{ "TIMG", IFF_TIMG },
	{ "TCTR", IFF_TCTR },
	{ "TWRP", IFF_TWRP },
	{ "TFP0", IFF_TFP0 },
	{ "TFP1", IFF_TFP1 },
	{ "CTEX", IFF_CTEX },
	{ "ILBM", IFF_ILBM },
	{ "PBM ", IFF_PBM },
	{ "BMHD", IFF_BMHD },
	{ "CMAP", IFF_CMAP },
	{ "BODY", IFF_BODY },
	{ "VDIF", IFF_VDIF },
	{ "TRAN", IFF_TRAN },
	{ "TREF", IFF_TREF },
	{ "TAAS", IFF_TAAS },
	{ "LUMI", IFF_LUMI },
	{ "SPEC", IFF_SPEC },
	{ "IMSQ", IFF_IMSQ },
	{ "REFL", IFF_REFL },
	{ "EDGE", IFF_EDGE },
	{ "DTEX", IFF_DTEX },
	{ "STEX", IFF_STEX },
	{ "RTEX", IFF_RTEX },
	{ "TTEX", IFF_TTEX },
	{ "LTEX", IFF_LTEX },
	{ "BTEX", IFF_BTEX },
	{ "VSPC", IFF_VSPC },
	{ "FACE", IFF_FACE },
	{ "CURV", IFF_CURV },
	{ "PACH", IFF_PACH },
	{ "TAGS", IFF_TAGS },
	{ "PTAG", IFF_PTAG },
	{ "CLIP", IFF_CLIP },
	{ "STIL", IFF_STIL },
	{ "ISEQ", IFF_ISEQ },
	{ "BLOK", IFF_BLOK },
	{ "IMAP", IFF_IMAP },
	{ "CHAN", IFF_CHAN },
	{ "TMAP", IFF_TMAP },
	{ "CNTR", IFF_CNTR },
	{ "SIZE", IFF_SIZE },
	{ "ROTA", IFF_ROTA },
	{ "PROJ", IFF_PROJ },
	{ "AXIS", IFF_AXIS },
	{ "IMAG", IFF_IMAG },
	{ "WRAP", IFF_WRAP },
	{ "WRPW", IFF_WRPW },
	{ "WRPH", IFF_WRPH },
	{ "AAST", IFF_AAST },
	{ "PIXB", IFF_PIXB },
	{ "TRNL", IFF_TRNL },
	{ "BUMP", IFF_BUMP },
	{ "ENAB", IFF_ENAB },
	{ "VMAP", IFF_VMAP },
	{ "TXUV", IFF_TXUV },
	{ "RGBA", IFF_RGBA },
	{ "", IFF_UNKNOWN }
};

// FUNCTION: 0x42f330
int read_file_iff_chunk_id(FILE *fp)
{
	char name[5];

	if (!fp)
		return IFF_UNKNOWN;
	safe_fread(name, 4, 1, fp);
	name[4] = 0;
	return get_iff_chunk_id_from_name(name);
}

// FUNCTION: 0x42f370
int read_memory_iff_chunk_id(char **data)
{
	char name[5];
	char *p = *data;

	name[0] = p[0];
	name[1] = p[1];
	name[2] = p[2];
	name[3] = p[3];
	name[4] = 0;
	*data += 4;
	return get_iff_chunk_id_from_name(name);
}

// FUNCTION: 0x42f3b0
int get_iff_chunk_id_from_name(char *name)
{
	int i;
	int id = IFF_UNKNOWN;

	for (i = 0; iff_chunk_names[i].id; i++)
	{
		if (!strcmp(name, iff_chunk_names[i].name))
		{
			id = iff_chunk_names[i].id;
			break;
		}
	}

	return id;
}

// FUNCTION: 0x42f400
void write_iff_chunk_name(FILE *fp, int id)
{
	int i;

	for (i = 0; ; i++)
	{
		if (!iff_chunk_names[i].id)
			break;
		if (id == iff_chunk_names[i].id)
			break;
	}

	if (id == iff_chunk_names[i].id)
		safe_fwrite(iff_chunk_names[i].name, 4, 1, fp);
}

// FUNCTION: 0x42f460
int read_file_big_endian_int(FILE *fp)
{
	unsigned char c;
	int value;

	safe_fread(&c, 1, 1, fp);
	value = c << 24;
	safe_fread(&c, 1, 1, fp);
	value += c << 16;
	safe_fread(&c, 1, 1, fp);
	value += c << 8;
	safe_fread(&c, 1, 1, fp);
	value += c;
	return value;
}

// FUNCTION: 0x42f4e0
int read_memory_big_endian_int(unsigned char **data)
{
	unsigned char *p = *data;
	unsigned char c = p[0];
	int value = c << 24;

	c = p[1];
	value += c << 16;
	c = p[2];
	value += c << 8;
	c = p[3];
	value += c;
	*data = p + 4;
	return value;
}

// FUNCTION: 0x42f520
int read_file_big_endian_short(FILE *fp)
{
	unsigned char c;
	unsigned short byte;
	short value;

	safe_fread(&c, 1, 1, fp);
	byte = c;
	value = byte << 8;
	safe_fread(&c, 1, 1, fp);
	byte = c;
	value |= byte;
	return value;
}

// FUNCTION: 0x42f570
int read_memory_big_endian_short(unsigned char **data)
{
	unsigned short value = ((*data)[0] << 8) + (*data)[1];

	*data += 2;
	return (short)value;
}

// FUNCTION: 0x42f5a0
int read_file_big_endian_word(FILE *fp)
{
	unsigned char c;
	unsigned short byte;
	unsigned short value;

	safe_fread(&c, 1, 1, fp);
	byte = c;
	value = byte << 8;
	safe_fread(&c, 1, 1, fp);
	byte = c;
	value |= byte;
	return value;
}

// FUNCTION: 0x42f5f0
int read_memory_big_endian_word(unsigned char **data)
{
	unsigned short value = ((*data)[0] << 8) + (*data)[1];

	*data += 2;
	return value;
}

// FUNCTION: 0x42f620
float read_file_big_endian_float(FILE *fp)
{
	unsigned char bytes[4];
	float value;

	safe_fread(bytes, 4, 1, fp);
	((unsigned char *)&value)[0] = bytes[3];
	((unsigned char *)&value)[1] = bytes[2];
	((unsigned char *)&value)[2] = bytes[1];
	((unsigned char *)&value)[3] = bytes[0];
	return value;
}

// FUNCTION: 0x42f660
float read_memory_big_endian_float(unsigned char **data)
{
	unsigned char *p = *data;
	float value;
	unsigned char *bytes = (unsigned char *)&value;

	bytes[0] = p[3];
	bytes[1] = p[2];
	bytes[2] = p[1];
	bytes[3] = p[0];
	*data = p + 4;
	return value;
}

// FUNCTION: 0x42f6a0
void write_big_endian_float(float value, FILE *fp)
{
	unsigned char bytes[4];

	bytes[0] = ((unsigned char *)&value)[3];
	bytes[1] = ((unsigned char *)&value)[2];
	bytes[2] = ((unsigned char *)&value)[1];
	bytes[3] = ((unsigned char *)&value)[0];
	safe_fwrite(bytes, 4, 1, fp);
}

// FUNCTION: 0x42f6e0
void write_big_endian_int(int value, FILE *fp)
{
	unsigned char bytes[4];

	bytes[0] = ((unsigned char *)&value)[3];
	bytes[1] = ((unsigned char *)&value)[2];
	bytes[2] = ((unsigned char *)&value)[1];
	bytes[3] = ((unsigned char *)&value)[0];
	safe_fwrite(bytes, 4, 1, fp);
}

// FUNCTION: 0x42f720
void write_big_endian_word(unsigned short value, FILE *fp)
{
	unsigned char bytes[2];

	bytes[0] = ((unsigned char *)&value)[1];
	bytes[1] = ((unsigned char *)&value)[0];
	safe_fwrite(bytes, 2, 1, fp);
}

/* LightWave's variable-length index: two bytes, or four when the first is 0xff. */
// FUNCTION: 0x42f750
int read_file_lightwave_index(int *size, FILE *fp)
{
	int value = (unsigned short)read_file_big_endian_word(fp);

	if (size)
		*size -= 2;
	if ((value & 0xff00) == 0xff00)
	{
		value = (value & 0xff) << 16;
		value += (unsigned short)read_file_big_endian_word(fp);
		if (size)
			*size -= 2;
	}
	return value;
}

// FUNCTION: 0x42f7b0
int read_memory_lightwave_index(int *size, unsigned char **data)
{
	int value = (unsigned short)read_memory_big_endian_word(data);

	if (size)
		*size -= 2;
	if ((value & 0xff00) == 0xff00)
	{
		value = (value & 0xff) << 16;
		value += (unsigned short)read_memory_big_endian_word(data);
		if (size)
			*size -= 2;
	}
	return value;
}

// FUNCTION: 0x42f810
int write_lightwave_index(unsigned int value, FILE *fp)
{
	if (value >= 0xff00)
	{
		write_big_endian_int(value | 0xff000000, fp);
		return 4;
	}
	write_big_endian_word(value, fp);
	return 2;
}

/* A string is padded to an even length. */
// FUNCTION: 0x42f840
int read_file_lightwave_string(char *string, FILE *fp)
{
	int length = 0;
	char c;

	while (1)
	{
		c = fgetc(fp);
		if (!c)
			break;
		string[length++] = c;
	}

	string[length++] = c;
	if (length & 1)
	{
		fgetc(fp);
		length++;
	}
	return length;
}

// FUNCTION: 0x42f880
int read_memory_lightwave_string(char *string, char **data)
{
	char *p = *data;
	int length = 0;
	char c;

	while (1)
	{
		c = *p++;
		if (!c)
			break;
		string[length++] = c;
	}

	string[length++] = c;
	if (length & 1)
	{
		p++;
		length++;
	}
	*data = p;
	return length;
}
