#include <strings/string_id.h>
#include <containers/u64_bst.h>
#include <debug/assert.h>
#include <strings/string.h>
#include <core/logger.h>
#include <memory/memory.h>
#include <utils/crc64.h>

// Global lookup table for saved strings.
static bt_node *nstring_id_lookup = 0;

nstring_id nstring_id_create(const char *str) {
	if (!str || string_length(str) == 0) {
		NERROR("nstring_id_create requires a valid pointer to a string and the string must have a nonzero length.");
		return INVALID_KSTRING_ID;
	}

	// Hash the string.
	nstring_id new_string_id = crc64(0, (const u8 *)str, string_length(str));
	// NOTE: A hash of 0 is never allowed.
	NASSERT_MSG(new_string_id != 0, string_format("nstring_id_create - provided string '%s' hashed to 0, an invalid value. Please change the string to something else to avoid this.", str));

	// Register in a global lookup table if not already there.
	const bt_node *entry = u64_bst_find(nstring_id_lookup, new_string_id);
	if (!entry) {
		bt_node_value value;
		value.str = string_duplicate(str);
		bt_node *inserted = u64_bst_insert(nstring_id_lookup, new_string_id, value);
		if (!inserted) {
			NERROR("Failed to save nstring_id string '%s' to global lookup table.");
		} else if (!nstring_id_lookup) {
			nstring_id_lookup = inserted;
		}
	}
	return new_string_id;
}

const char *nstring_id_string_get(nstring_id stringid) {
	const bt_node *entry = u64_bst_find(nstring_id_lookup, stringid);
	if (entry) {
		// NOTE: For now, just return the existing pointer to the string.
		// If this ever becomes a problem, return a copy instead.
		return entry->value.str;
	}

	return 0;
}

char *nstring_id_join(const nstring_id *strings, u32 count, char delimiter) {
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
		const char *str = nstring_id_string_get(strings[i]);
		lengths[i] = string_length(str);
		total_length += lengths[i];
	}

	// Space for delimiters
	total_length += count;

	char *out_str = nalloc(sizeof(char) * total_length, MEMORY_TAG_STRING);
	u32 offset = 0;
	for (u32 i = 0; i < count; ++i) {
		nsprintf(out_str + offset, "%s%c", nstring_id_string_get(strings[i]), delimiter);
		offset += lengths[i] + 1;
	}

	// Null-terminate the string
	out_str[total_length - 1] = 0;

	nfree(lengths);

	return out_str;
}

void nstring_id_shutdown(void) {
	u64_bst_cleanup_with_strings(nstring_id_lookup);
}