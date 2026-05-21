#include "version.h"

/* Version information - statically allocated, no heap */
static const char VERSION_STRING[] = "1.0.0";

const char *version_get_version(void)
{
    return VERSION_STRING;
}

int version_get_major(void)
{
    return 1;
}

int version_get_minor(void)
{
    return 0;
}

int version_get_patch(void)
{
    return 0;
}