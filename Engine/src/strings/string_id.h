#pragma once
#include <core/defines.h>

/**
 * @brief A nstring_id is a string hash made for quick comparisons versus traditional string comparisons.
 *
 * A kname's hash is generated from a case-sensitive version of a string. The original string
 * may be looked up and retrieved at any time using nstring_id_string_get().
 */
typedef u64 nstring_id;

/** @brief Represents an invalid nstring_id, which is essentially used to represent a null or empty string. */
#define INVALID_KSTRING_ID 0

/**
 * Creates a nstring_id for the given string. This creates a hash of the string
 * for quick comparisons. A copy of the original string is maintained within
 * an internal global lookup table, where the hash provided (i.e. nstring_id) is
 * the lookup key. NOTE: nstring_ids are case-sensitive!
 * NOTE: A hash of 0 is never allowed here.
 *
 * @param str The source string to use while creating the nstring_id.
 * @returns The hashed nstring_id.
 */
NAPI nstring_id nstring_id_create(const char *str);

/**
 * Attempts to get the original string associated with the given kname.
 * This will only work if the name was originally registered in the internal
 * global lookup table.
 *
 * @param name The nstring_id to lookup.
 * @returns A constant pointer to the string if found, otherwise 0/null. NOTE: Do *NOT* free this string!
 */
NAPI const char *nstring_id_string_get(nstring_id stringid);

NAPI char *nstring_id_join(const nstring_id *strings, u32 count, char delimiter);

NAPI void nstring_id_shutdown(void);