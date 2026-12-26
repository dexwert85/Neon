#include <strings/name.h>
#include <stdarg.h>
#include <containers/u64_bst.h>
#include <debug/assert.h>
#include <core/logger.h>
#include <memory/memory.h>
#include <strings/string.h>
#include <utils/crc64.h>

// Global lookup table for saved names.
static bt_node *string_lookup = 0;

nname nname_create(const char *str) {
	if (!str || string_length(str) == 0) {
		return INVALID_KNAME;
	}

	// Take a copy of the string to hash.
	char *copy = string_duplicate(str);
	// Convert it to lowercase _before_ hashing.
	string_to_lower(copy);

	// Hash the lowercase string.
	nname name = crc64(0, (const u8 *)copy, string_length(copy));
	// NOTE: A hash of 0 is never allowed.
	NASSERT_MSG(name != 0, string_format("nname_create - provided string '%s' hashed to 0, an invalid value. Please change the string to something else to avoid this.", str));

	// Dispose of the lowercase string.
	string_free(copy);

	// Register in a global lookup table if not already there.
	const bt_node *entry = u64_bst_find(string_lookup, name);
	if (!entry) {
		// Take a copy in case it was dynamically allocated and might
		// later be freed. Storing a copy of the *original* string for reference,
		// even though this is _not_ what is used for lookup.
		bt_node_value value;
		value.str = string_duplicate(str);
		bt_node *inserted = u64_bst_insert(string_lookup, name, value);
		if (!inserted) {
			NERROR("Failed to save nname string '%s' to global lookup table.");
		} else if (!string_lookup) {
			string_lookup = inserted;
		}
	}
	return name;
}

nname nname_format (const char *format, ...) {
	if (!format) {
		return 0;
	}

	__builtin_va_list arg_ptr;
	va_start(arg_ptr, format);
	char *result = string_format_v(format, arg_ptr);
	va_end(arg_ptr);

	nname new_nname = nname_create(result);
	string_free(result);

	return new_nname;
}

const char *nname_string_get (nname name) {
	if (name == INVALID_KNAME) {
		return 0;
	}

	const bt_node *entry = u64_bst_find(string_lookup, name);
	if (entry) {
		// NOTE: For now, just return the existing pointer to the string.
		// If this ever becomes a problem, return a copy instead.
		return entry->value.str;
	}

	return 0;
}

char *nname_join (const nname *strings, u32 count, char delimiter) {
	if (!strings || !count) {
		return 0;
	}
	if (delimiter == 0) {
		NERROR("string_join cannot be used with a null terminator character as the delimiter.");
		return 0;
	}

	u32 total_length = 0;
	u32 *lengths = NALLOC_TYPE_CARRAY(u32, count);
	for (u32 i = 0; i < count; ++i) {
		const char *str = nname_string_get(strings[i]);
		lengths[i] = string_length(str);
		total_length += lengths[i];
	}

	// Space for delimiters
	total_length += (count - 1);

	char *out_str = NALLOC_TYPE_CARRAY(char, total_length);
	u32 offset = 0;
	for (u32 i = 0; i < count; ++i) {
		nsprintf(out_str + offset, "%s%c", nname_string_get(strings[i]), delimiter);
		offset += lengths[i] + 1;
	}

	// Overwrite the final delimiter character with null terminator.
	out_str[total_length - 1] = 0;

	nfree(lengths);

	return out_str;
}

void nname_shutdown (void) {
	u64_bst_cleanup_with_strings(string_lookup);
}