#ifndef VERSION_H
#define VERSION_H

/**
 * Get the version string.
 * Returns a statically allocated string.
 */
const char *version_get_version(void);

/**
 * Get the major version number.
 */
int version_get_major(void);

/**
 * Get the minor version number.
 */
int version_get_minor(void);

/**
 * Get the patch version number.
 */
int version_get_patch(void);

#endif /* VERSION_H */