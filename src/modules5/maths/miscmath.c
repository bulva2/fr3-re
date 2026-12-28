/* \modules5\maths\miscmath.c: small maths helpers. Names are FR2's. */

#include <math.h>
#include <fpu.h>
#include <maths.h>

// FUNCTION: 0x42ab00
int ibound(int value, int min, int max)
{
	if (value < min)
		return min;
	if (value > max)
		return max;
	return value;
}

// FUNCTION: 0x42ab10
unsigned int uibound(unsigned int value, unsigned int min, unsigned int max)
{
	if (value < min)
		return min;
	if (value > max)
		return max;
	return value;
}

// FUNCTION: 0x42ab20
float fast_modf(float value, float *iptr)
{
	int i;

	float_to_int(value, &i);
	value -= (float)i;
	*iptr = (float)i;
	return value;
}

// FUNCTION: 0x42ab60
float frac(float value)
{
	float i;

	return fast_modf(value, &i);
}

// FUNCTION: 0x42ab80
int log_base_2(int val)
{
	int result = 0;

	while (val >>= 1)
		result++;

	return result;
}

// FUNCTION: 0x42ab90
int roundup_pow2(int val)
{
	int orig_val = val;
	int result = 0;
	int bit_count = 0;

	while (val)
	{
		if (val & 1)
			bit_count++;
		val >>= 1;
		result++;
	}

	if (bit_count <= 1)
		result = orig_val;
	else
		result = 1 << result;
	return result;
}

// FUNCTION: 0x42abd0
void quantize_value(float *val, float tolerance)
{
	float dl;
	float x = *val;
	float dh;
	float low = x / tolerance;
	float high = low;

	low = (float)floor(low) * tolerance;
	high = (float)ceil(high) * tolerance;
	dl = (float)fabs(x - low);
	dh = (float)fabs(x - high);
	if (dh > dl)
		*val = low;
	else
		*val = high;
}
