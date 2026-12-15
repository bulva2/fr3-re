/* \fr3\source\misc\tags.c: registers the application file tags. Original range 0x4f8e90-0x4f8ead. Path and name from FR2. */

#include <file_tag.h>

// FUNCTION: 0x4f8e90
void initialise_application_file_tag_system(void)
{
	initialise_file_tag_database(FILE_TAG_APPLICATION_DATABASE, 0, NUMBER_OF_APPLICATION_FILE_TAGS, application_file_tags);
}
