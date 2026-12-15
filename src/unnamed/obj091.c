/* Object 91: quicksort and binary search over arrays of any element size; file name unknown. The quicksort has the
   shape and local names of FR2's quicksort_texture_list and quicksort_sound_instance_sub_list. */

#include <sort.h>

static void func_42f180(void *array, int number_of_elements, int element_size, int (*compare)(void *a, void *b),
	int left, int right);

// FUNCTION: 0x42f160
void func_42f160(void *array, int number_of_elements, int element_size, int (*compare)(void *a, void *b))
{
	if (number_of_elements > 1)
		func_42f180(array, number_of_elements, element_size, compare, 0, number_of_elements - 1);
}

// FUNCTION: 0x42f180
static void func_42f180(void *array, int number_of_elements, int element_size, int (*compare)(void *a, void *b),
	int left, int right)
{
	int i = left;
	int loop;
	char *elements = array;
	int j = right;
	char *x = elements + (left + right) / 2 * element_size;
	char *b;

	do
	{
		char *q;
		char *a;
		char *p = elements + i * element_size;
		char y;
		int result = compare(x, p);

		while (result > 0 && i < right)
		{
			i++;
			p = elements + i * element_size;
			result = compare(x, p);
		}
		q = elements + j * element_size;
		result = compare(x, q);
		while (result < 0 && j > left)
		{
			j--;
			q = elements + j * element_size;
			result = compare(x, q);
		}
		if (i <= j)
		{
			if (x == p)
				x = q;
			else if (x == q)
				x = p;
			a = p;
			b = q;
			for (loop = 0; loop < element_size; loop++)
			{
				y = *a;
				*a = *b;
				*b = y;
				a++;
				b++;
			}
			i++;
			j--;
		}
	} while (i <= j);
	if (left < j)
		func_42f180(array, number_of_elements, element_size, compare, left, j);
	if (i < right)
		func_42f180(array, number_of_elements, element_size, compare, i, right);
}

/* Returns the index of the element that equals key, or -1. */
// FUNCTION: 0x42f2d0
int func_42f2d0(void *key, void *array, int first, int last, int element_size, int (*compare)(void *a, void *b))
{
	int high;
	char *elements;
	int low = first;

	high = last;
	elements = array;
	while (low <= high)
	{
		int middle = (low + high) / 2;
		int result = compare(key, elements + middle * element_size);

		if (result < 0)
			high = middle - 1;
		else if (result > 0)
			low = middle + 1;
		else
			return middle;
	}
	return -1;
}
