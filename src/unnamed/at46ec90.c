/* Original names and file unknown (names are addresses): a pool of 1500 list elements. */

#include <string.h>
#include <safemem.h>

#define NUMBER_OF_ELEMENTS 1500

typedef struct ELEMENT_46EC90
{
	char data_0[0x4c];
	struct ELEMENT_46EC90 *next;
} ELEMENT_46EC90;

typedef struct
{
	int data_0;
	ELEMENT_46EC90 *first;
} OWNER_46EC90;

extern void initialise_particle_emitters(void);

extern ELEMENT_46EC90 *data_59065c;
int number_of_free_elements;
ELEMENT_46EC90 *free_elements;

#include <partsys.h>

// FUNCTION: 0x46ec90
void func_46ec90(void)
{
	ELEMENT_46EC90 *element;
	int i;

	free_elements = 0;
	number_of_free_elements = 0;
	data_59065c = safe_malloc_aligned_memory(particle_mem_pool, NUMBER_OF_ELEMENTS * sizeof(ELEMENT_46EC90), 0);
	for (i = 0; i < NUMBER_OF_ELEMENTS; i++)
	{
		memset(&data_59065c[i], 0, sizeof(ELEMENT_46EC90));
		element = &data_59065c[i];
		element->next = free_elements;
		free_elements = element;
		number_of_free_elements++;
	}
	do
		element = element->next;
	while (element);
	initialise_particle_emitters();
}

// FUNCTION: 0x46ed10
ELEMENT_46EC90 *func_46ed10(OWNER_46EC90 *owner, int unused)
{
	ELEMENT_46EC90 *element;

	if (!free_elements)
		return 0;
	element = free_elements;
	free_elements = element->next;
	element->next = 0;
	element->next = owner->first;
	owner->first = element;
	number_of_free_elements--;
	return element;
}

// FUNCTION: 0x46ed50
void func_46ed50(ELEMENT_46EC90 *element)
{
	element->next = free_elements;
	free_elements = element;
	number_of_free_elements++;
}

// FUNCTION: 0x46ed70
int func_46ed70(void)
{
	return number_of_free_elements;
}

// FUNCTION: 0x46ed80
int func_46ed80(void)
{
	return NUMBER_OF_ELEMENTS - number_of_free_elements;
}
