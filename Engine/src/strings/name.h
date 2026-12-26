#pragma once
#include <core/defines.h>

/** @brief Represents an invalid nname, which is essentially used to represent "no name". */
#define INVALID_KNAME 0

/**
 * @brief A nname is a string hash made for quick comparisons versus traditional string comparisons.
 *
 * A nname's hash is generated from a lowercased version of a string. The original string (with original
 * casing) may be looked up and retrieved at any time using nname_string_get().
 */
typedef u64 nname;

/**
 * Creates a nname for the given string. This creates a hash of the string
 * for quick comparisons. A copy of the original string is maintained within
 * an internal global lookup table, where the hash provided (i.e. nname) is
 * the lookup key. NOTE: nnames are case-insensitive!
 *
 * NOTE: A hash of 0 is never allowed here.
 *
 * @param str The source string to use while creating the nname.
 * @returns The hashed nname.
 */
NAPI nname nname_create(const char *str);

/**
 * Creates a new nname using the provided format string and parameters. If formatting is not required,
 * use nname_create() instead. Automatically handles string free internally.
 *
 * @see string_format in kstring.h.
 *
 * @param format The format string.
 * @param ... The format arguments.
 * @returns A new nname created using the formatted string.
 */
NAPI nname nname_format(const char *format, ...);

/**
 * Attempts to get the original string associated with the given nname.
 * This will only work if the name was originally registered in the internal
 * global lookup table. Also returns 0/null if INVALID_KNAME/0 is provided as the name.
 *
 * @param name The nname to lookup.
 * @returns A constant pointer to the string if found, otherwise 0/null. NOTE: Do *NOT* free this string!
 */
NAPI const char *nname_string_get(nname name);

NAPI char *nname_join(const nname *strings, u32 count, char delimiter);

NAPI void nname_shutdown(void);