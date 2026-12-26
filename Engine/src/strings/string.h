#pragma once
#include <stdarg.h>
#include <core/defines.h>

NAPI char *_nstrchr (const char *str, i32 c);
NAPI char *_nstrstr (const char *haystack, const char *needle);
NAPI i32 _nisdigit (int c);
NAPI i32 _nisalpha (i32 c);

#define USE_STB_SPRINTF 1
#ifdef USE_STB_SPRINTF
#	include <vendor/stb_printf.h>
#	define nsnprintf stbsp_snprintf
#	define nsprintf stbsp_sprintf
#	define nvsnprintf stbsp_vsnprintf
#	define nvsprintf stbsp_vsprintf
// Not STB-provided, but still required to get rid of some std lib things.
#	define nstrchr _nstrchr
#	define nstrstr _nstrstr
#	define nisdigit _nisdigit
#	define nisalpha _nisalpha
#else
#	include <stdio.h>
#	define nsnprintf snprintf
#	define nsprintf sprintf
#	define nvsnprintf vsnprintf
#	define nvsprintf vsprintf
#	define nstrchr strchr
#	define nstrstr strstr
#	define nisdigit isdigit
#	define nisalpha isalpha
#endif

typedef unsigned short nwchar;

/**
 * @brief Gets the number of bytes of the given string, minus the null terminator.
 *
 * NOTE: For strings without a null terminator, use string_nlength instead.
 *
 * @param str The string whose length to obtain.
 * @returns The length of the string.
 */
NAPI u64 string_length(const char *str);

/**
 * @brief Gets the length of a string in UTF-8 (potentially multibyte) characters, minus the null terminator.
 *
 * NOTE: For strings without a null terminator, use string_utf8_nlength instead.
 *
 * @param str The string to examine.
 * @return The UTF-8 length of the string.
 */
NAPI u32 string_utf8_length(const char *str);

/**
 * @brief Gets the number of bytes of the given string, minus the null terminator, but at most max_len.
 * This function only ever looks at the bytes pointed to in str up until, but never beyond, max_len - 1.
 *
 * @param str The string whose length to obtain.
 * @param max_len The maximum number of bytes to examine in the string.
 * @returns The length of the string, at most max_len.
 */
NAPI u64 string_nlength(const char *str, u32 max_len);

/**
 * @brief Gets the number of characters (multibyte = 1 character) of a string in UTF-8 (potentially multibyte) characters, minus the null terminator, but at most max_len.
 * This function only ever looks at the characters pointed to in str up until, but never beyond, max_len - 1.
 *
 * @param str The string to examine.
 * @param max_len The maximum number of characters to examine in the string.
 * @return The number of multibyte characters in the string, at most max_len.
 */
NAPI u32 string_utf8_nlength(const char *str, u32 max_len);

/**
 * @brief Obtains bytes needed from the byte array to form a UTF-8 codepoint,
 * also providing how many bytes the current character is.
 *
 * @param bytes The byte array to choose from.
 * @param offset The offset in bytes to start from.
 * @param out_codepoint A pointer to hold the UTF-8 codepoint.
 * @param out_advance A pointer to hold the advance, or how many bytes the codepoint takes.
 * @return True on success; otherwise false for invalid/unsupported UTF-8.
 */
NAPI b8 bytes_to_codepoint(const char *bytes, u32 offset, i32 *out_codepoint, u8 *out_advance);

/**
 * @brief Indicates if the provided character is considered whitespace.
 *
 * @param c The character to examine.
 * @return True if whitespace; otherwise false.
 */
NAPI b8 char_is_whitespace(char c);

/**
 * @brief Indicates if the provided codepoint is considered whitespace.
 *
 * @param codepoint The codepoint to examine.
 * @return True if whitespace; otherwise false.
 */
NAPI b8 codepoint_is_whitespace(i32 codepoint);

/**
 * @brief Duplicates the provided string. Note that this allocates new memory,
 * which should be freed by the caller.
 * @param str The string to be duplicated.
 * @returns A pointer to a newly-created character array (string).
 */
NAPI char *string_duplicate(const char *str);

/**
 * @brief Frees the memory of the given string.
 *
 * @param str The string to be freed.
 */
NAPI void string_free(const char *str);

NAPI i64 nstr_ncmp(const char *str0, const char *str1, u32 max_len);

NAPI i64 nstr_ncmpi(const char *str0, const char *str1, u32 max_len);

/**
 * @brief Case-sensitive string comparison.
 * @param str0 The first string to be compared.
 * @param str1 The second string to be compared.
 * @returns True if the same, otherwise false.
 */
NAPI b8 strings_equal(const char *str0, const char *str1);

/**
 * @brief Case-insensitive string comparison.
 * @param str0 The first string to be compared.
 * @param str1 The second string to be compared.
 * @returns True if the same, otherwise false.
 */
NAPI b8 strings_equali(const char *str0, const char *str1);

/**
 * @brief Case-sensitive string comparison, where comparison stops at max_len.
 *
 * @param str0 The first string to be compared.
 * @param str1 The second string to be compared.
 * @param max_len The maximum number of bytes to be compared.
 * @return True if the same, otherwise false.
 */
NAPI b8 strings_nequal(const char *str0, const char *str1, u32 max_len);

/**
 * @brief Case-insensitive string comparison, where comparison stops at max_len.
 *
 * @param str0 The first string to be compared.
 * @param str1 The second string to be compared.
 * @param max_len The maximum number of bytes to be compared.
 * @return True if the same, otherwise false.
 */
NAPI b8 strings_nequali(const char *str0, const char *str1, u32 max_len);

/**
 * @brief Performs string formatting against the given format string and parameters.
 *
 * Accepts custom format options:
 *   Vector types - %V#[D][.N], where # is number of elements, D optionally converts radians
 *     to degrees before printing, and .N is the number of places after the decimal point, clamped to 8.
 *     Ex: %V3D.4 displays a vec3, converts to degrees and uses 4 decimal places.
 *   NNames - %n, pass a nname argument and nname_string_get is called automatically.
 *   NStrings - %N, pass a nstring argument and nstring_cstr is called automatically.
 * NOTE: that this performs a dynamic allocation and should be freed by the caller.
 *
 * @param format The format string to use for the operation
 * @param ... The format arguments.
 * @returns The newly-formatted string (dynamically allocated).
 */
NAPI char *string_format(const char *format, ...);

/**
 * @brief Performs variadic string formatting against the given format string and va_list.
 * NOTE: that this performs a dynamic allocation and should be freed by the caller.
 *
 * @param format The string to be formatted.
 * @param va_listp The variadic argument list.
 * @returns The newly-formatted string (dynamically allocated).
 */
NAPI char *string_format_v(const char *format, va_list va_listp);

/**
 * @brief Performs string formatting to dst given format string and parameters.
 * @deprecated
 * @note This version of the function is unsafe. Use string_format() instead.
 * @param dst The dstination for the formatted string.
 * @param format The format string to use for the operation
 * @param ... The format arguments.
 * @returns The length of the newly-formatted string.
 */
NDEPRECATED("This version of string format is legacy, and unsafe. Use string_nformat() or string_format() instead.")
NAPI i32 string_format_unsafe(char *dst, const char *format, ...);

/**
 * @brief Performs variadic string formatting to dst given format string and va_list.
 * @deprecated
 * @note This version of the function is unsafe. Use string_format() instead.
 * @param dst The dstination for the formatted string.
 * @param format The string to be formatted.
 * @param va_list The variadic argument list.
 * @returns The size of the data written.
 */
NDEPRECATED("This version of string format variadic is legacy, and unsafe. Use string_nformat_v() or string_format_v() instead.")
NAPI i32 string_format_v_unsafe(char *dst, const char *format, void *va_list);

/**
 * @brief Performs string formatting to dst given format string up to max_len length in bytes and parameters.
 *
 * @param dst A pointer to the dstination buffer. Must be at least max_len large.
 * @param max_len The maximum number of bytes to be output.
 * @param format The string to be formatted.
 * @param ... The format arguments.
 * @returns The size of the data written. -1 if failed.
 */
NAPI i32 string_nformat(char *dst, u32 max_len, const char *format, ...);

/**
 * @brief Performs variadic string formatting to dst given format string up to max_len length in bytes and va_list.
 *
 * @param dst A pointer to the dstination buffer. Must be at least max_len large.
 * @param max_len The maximum number of bytes to be output.
 * @param format The string to be formatted.
 * @param va_list The variadic argument list.
 * @returns The size of the data written. -1 if failed.
 */
NAPI i32 string_nformat_v(char *dst, u32 max_len, const char *format, void *va_list);

/**
 * @brief Empties the provided string by setting the first character to 0.
 *
 * @param str The string to be emptied.
 * @return A pointer to str.
 */
NAPI char *string_empty(char *str);

/**
 * @brief Copies the string in src to dst. Does not perform any allocations.
 * @param dst The dstination string.
 * @param src The src string.
 * @returns A pointer to the dstination string.
 */
NAPI char *string_copy(char *dst, const char *src);

/**
 * @brief Copies the bytes in the src buffer into the dst buffer up to the given length. Does not perform any allocations.
 * Any remaining length after a 0 terminator will be zero-padded unless max_len is U32_MAX.
 *
 * @param dst A pointer to the dstination buffer. Must be at least max_len large.
 * @param src A constant pointer to the src buffer.
 * @param length The maximum number of bytes to be copied.
 * @returns A pointer to the dstination string.
 */
NAPI char *string_ncopy(char *dst, const char *src, u32 max_len);

/**
 * @brief Performs an in-place trim of the provided string.
 * This removes all whitespace from both ends of the string.
 *
 * Done by placing zeroes in the string at relevant points.
 * @param str The string to be trimmed.
 * @returns A pointer to the trimmed string.
 */
NAPI char *string_trim(char *str);

/**
 * @brief Gets a substring of the src string between start and length or to the end of the string.
 * If length is negative, goes to the end of the string.
 *
 * Done by placing zeroes in the string at relevant points.
 * @param str The string to be trimmed.
 */
NAPI void string_mid(char *dst, const char *src, i32 start, i32 length);

/**
 * @brief Returns the index of the first occurance of c in str; otherwise -1.
 *
 * @param str The string to be scanned.
 * @param c The character to search for.
 * @return The index of the first occurance of c; otherwise -1 if not found.
 */
NAPI i32 string_index_of(const char *str, char c);

/**
 * @brief Returns the index of the last occurance of c in str; otherwise -1.
 *
 * @param str The string to be scanned.
 * @param c The character to search for.
 * @return The index of the last occurance of c; otherwise -1 if not found.
 */
NAPI i32 string_last_index_of(const char *str, char c);

/**
 * @brief Returns the index of the first occurance of str_1 in str_0; otherwise -1.
 *
 * @param str_0 The string to be scanned.
 * @param str_1 The substring to search for.
 * @return The index of the first occurance of str_1; otherwise -1 if not found.
 */
NAPI i32 string_index_of_str(const char *str_0, const char *str_1);

/**
 * @brief Returns the index of the first occurance of str_1 in str_0; otherwise -1. Case-insensitive.
 *
 * @param str_0 The string to be scanned.
 * @param str_1 The substring to search for.
 * @return The index of the first occurance of str_1; otherwise -1 if not found.
 */
NAPI i32 string_index_of_stri(const char *str_0, const char *str_1);

/**
 * @brief Indicates if str_0 starts with str_1. Case-sensitive.
 *
 * @param str_0 The string to be scanned.
 * @param str_1 The substring to search for.
 * @return True if str_0 starts with str_1; otherwise false.
 */
NAPI b8 string_starts_with(const char *str_0, const char *str_1);

/**
 * @brief Indicates if str_0 starts with str_1. Case-insensitive.
 *
 * @param str_0 The string to be scanned.
 * @param str_1 The substring to search for.
 * @return True if str_0 starts with str_1; otherwise false.
 */
NAPI b8 string_starts_withi(const char *str_0, const char *str_1);

NAPI void string_insert_char_at(char *dst, const char *src, u32 pos, char c);
NAPI void string_insert_str_at(char *dst, const char *src, u32 pos, const char *str);
NAPI void string_remove_at(char *dst, const char *src, u32 pos, u32 length);

/**
 * @brief Replaces the first instance of char find with the one provided (replace).
 * Done in place.
 *
 * @param str The string to be operated on.
 * @param find The character to search for.
 * @param replace The character to replace find with.
 * @return Index of the replaced char, or -1 if not found.
 */
NAPI i32 string_replace_char(char *str, char find, char replace);

/**
 * @brief Replaces all instances of char find with the one provided (replace).
 * Done in place.
 *
 * @param str The string to be operated on.
 * @param find The character to search for.
 * @param replace The character to replace find with.
 * @return Count of instances found and replaced.
 */
NAPI u32 string_replace_char_all(char *str, char find, char replace);

/**
 * @brief Attempts to parse a 32-bit floating-point number from the provided string.
 *
 * @param str The string to parse from. Should *not* be postfixed with 'f'.
 * @param f A pointer to the float to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_f32(const char *str, f32 *f);

/**
 * @brief Creates a string representation of the provided float.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param f The float to convert to string.
 * @return The string representation of the provided float.
 */
NAPI const char *f32_to_string(f32 f);

/**
 * @brief Attempts to parse a 64-bit floating-point number from the provided string.
 *
 * @param str The string to parse from.
 * @param f A pointer to the float to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_f64(const char *str, f64 *f);

/**
 * @brief Creates a string representation of the provided 64-bit float.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param f The 64-bit float to convert to string.
 * @return The string representation of the provided 64-bit float.
 */
NAPI const char *f64_to_string(f64 f);

/**
 * @brief Attempts to parse an 8-bit signed integer from the provided string.
 *
 * @param str The string to parse from.
 * @param i A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_i8(const char *str, i8 *i);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param i The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *i8_to_string(i8 i);

/**
 * @brief Attempts to parse a 16-bit signed integer from the provided string.
 *
 * @param str The string to parse from.
 * @param i A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_i16(const char *str, i16 *i);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param i The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *i16_to_string(i16 i);

/**
 * @brief Attempts to parse a 32-bit signed integer from the provided string.
 *
 * @param str The string to parse from.
 * @param i A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_i32(const char *str, i32 *i);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param i The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *i32_to_string(i32 i);

/**
 * @brief Attempts to parse a 64-bit signed integer from the provided string.
 *
 * @param str The string to parse from.
 * @param i A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_i64(const char *str, i64 *i);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param i The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *i64_to_string(i64 i);

/**
 * @brief Attempts to parse an 8-bit unsigned integer from the provided string.
 *
 * @param str The string to parse from.
 * @param u A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_u8(const char *str, u8 *u);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param u The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *u8_to_string(u8 u);

/**
 * @brief Attempts to parse a 16-bit unsigned integer from the provided string.
 *
 * @param str The string to parse from.
 * @param u A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_u16(const char *str, u16 *u);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param u The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *u16_to_string(u16 u);

/**
 * @brief Attempts to parse a 32-bit unsigned integer from the provided string.
 *
 * @param str The string to parse from.
 * @param u A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_u32(const char *str, u32 *u);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param u The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *u32_to_string(u32 u);

/**
 * @brief Attempts to parse a 64-bit unsigned integer from the provided string.
 *
 * @param str The string to parse from.
 * @param u A pointer to the int to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_u64(const char *str, u64 *u);

/**
 * @brief Creates a string representation of the provided integer.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param u The integer to create a string from.
 * @return The string representation of the provided integer.
 */
NAPI const char *u64_to_string(u64 u);

/**
 * @brief Attempts to parse a boolean from the provided string.
 * "true" or "1" are considered true; anything else is false.
 *
 * @param str The string to parse from. "true" or "1" are considered true; anything else is false.
 * @param b A pointer to the boolean to write to.
 * @return True if parsed successfully; otherwise false.
 */
NAPI b8 string_to_bool(const char *str, b8 *b);

/**
 * @brief Creates a string representation of the provided boolean, i.e. "false" for false/0 and
 * "true" for everything else.
 * NOTE: string is dynamically allocated, so the caller should free it.
 *
 * @param b The boolean to create a string from.
 * @return The string representation of the provided boolean.
 */
NAPI const char *bool_to_string(b8 b);

/**
 * @brief Splits the given string by the delimiter provided and stores in the
 * provided darray. Optionally trims each entry.
 * NOTE: A string allocation occurs for each entry, and MUST be freed by the caller.
 *
 * @param str The string to be split.
 * @param delimiter The character to split by.
 * @param str_darray A pointer to a darray of char arrays to hold the entries. NOTE: must be a darray.
 * @param trim_entries Trims each entry if true.
 * @param include_empty Indicates if empty entries should be included.
 * @param escape_strings If a double-quote is run across, don't split delimiter inside it.
 * @return The number of entries yielded by the split operation.
 */
NAPI u32 string_split(const char *str, char delimiter, char ***str_darray, b8 trim_entries, b8 include_empty, b8 escape_strings);

/**
 * @brief Cleans up string allocations in str_darray, but does not
 * free the darray itself.
 *
 * @param str_darray The darray to be cleaned up.
 */
NAPI void string_cleanup_split_darray(char **str_darray);

/**
 * @brief Cleans up string allocations in str_array and frees the array itself.
 *
 * NOTE: Not for use with darrays! Use string_cleanup_split_darray() instead or memory will be leaked.
 *
 * @param str_array The array to be cleaned up and freed.
 * @param length The number of string elements in the array.
 */
NAPI void string_cleanup_array(const char **str_array, u32 length);

/**
 * @brief Splits the given string by the delimiter provided and stores in the
 * provided fixed-size array. Optionally trims each entry.
 * NOTE: A string allocation occurs for each entry, and MUST be freed by the caller.
 *
 * @param str The string to be split.
 * @param delimiter The character to split by.
 * @param max_count The maximum number of entries to split.
 * @param str_darray A fixed-size array of char arrays. Must be large enough to hold max_count entries.
 * @param trim_entries Trims each entry if true.
 * @param include_empty Indicates if empty entries should be included.
 * @return The number of entries yielded by the split operation.
 */
NAPI u32 string_nsplit(const char *str, char delimiter, u32 max_count, char **str_array, b8 trim_entries, b8 include_empty);

/**
 * @brief Cleans up string allocations in the fixed-size str_array, but does not
 * free the array itself.
 *
 * @param str_darray The fixed-size array to be cleaned up.
 * @param max_count The number of entries (and thus the size) of the fixed-size array.
 */
NAPI void string_cleanup_split_array(char **str_array, u32 max_count);

/**
 * Appends append to src and returns a new string.
 * @param dst The dstination string.
 * @param src The string to be appended to.
 * @param append The string to append to src.
 * @returns A new string containing the concatenation of the two strings.
 */
NAPI void string_append_string(char *dst, const char *src, const char *append);

/**
 * @brief Appends the supplied integer to src and outputs to dst.
 *
 * @param dst The dstination for the string.
 * @param src The string to be appended to.
 * @param i The integer to be appended.
 */
NAPI void string_append_int(char *dst, const char *src, i64 i);

/**
 * @brief Appends the supplied float to src and outputs to dst.
 *
 * @param dst The dstination for the string.
 * @param src The string to be appended to.
 * @param f The float to be appended.
 */
NAPI void string_append_float(char *dst, const char *src, f32 f);

/**
 * @brief Appends the supplied boolean (as either "true" or "false") to src and outputs to dst.
 *
 * @param dst The dstination for the string.
 * @param src The string to be appended to.
 * @param b The boolean to be appended.
 */
NAPI void string_append_bool(char *dst, const char *src, b8 b);

/**
 * @brief Appends the supplied character to src and outputs to dst.
 *
 * @param dst The dstination for the string.
 * @param src The string to be appended to.
 * @param c The character to be appended.
 */
NAPI void string_append_char(char *dst, const char *src, char c);

/**
 * @brief Joins the array of strings given with the provided delimiter. The delimiter is not
 * used after the final entry.
 *
 * NOTE: This function dynamically allocates string memory. The string should be freed by the caller.
 *
 * @param strings The array of strings to be joined.
 * @param count The number of strings to be joined.
 * @param delimiter The delimiter character to join with.
 *
 * @returns The joined string. Should be freed by the caller.
 */
NAPI char *string_join(const char **strings, u32 count, char delimiter);

/**
 * @brief Extracts the directory from a full file path.
 *
 * @param path The full path to extract from.
 * @return The the directory.
 */
NAPI const char *string_directory_from_path(const char *path);

/**
 * @brief Extracts the filename (including file extension) from a full file path.
 *
 * NOTE: This function dynamically allocates string memory. The string should be freed by the caller.
 *
 * @param path The full path to extract from.
 * @return The filename with extension.
 */
NAPI const char *string_filename_from_path(const char *path);

/**
 * @brief Extracts the filename (excluding file extension) from a full file path.
 *
 * NOTE: This function dynamically allocates string memory. The string should be freed by the caller.
 *
 * @param path The full path to extract from.
 * @return The filename without extension.
 */
NAPI const char *string_filename_no_extension_from_path(const char *path);

/**
 * @brief Attempts to get the file extension from the given path. Allocates a new string which should be freed.
 *
 * NOTE: This function dynamically allocates string memory. The string should be freed by the caller.
 *
 * @param path The full path to extract from.
 * @param include_dot Indicates if the '.' should be included in the output.
 * @returns The extension on success; otherwise 0.
 */
NAPI const char *string_extension_from_path(const char *path, b8 include_dot);

/**
 * @brief Convert local file URI (i.e. file://) to a filesystem path.
 *
 * NOTE: This function dynamically allocates string memory. The string should be freed by the caller.
 *
 * @param uri The file URI to decode.
 * @returns The decoded local file path on success; otherwise KNULL.
 */
NAPI const char *string_from_file_uri(const char *uri);

/**
 * @brief Convert local file URI (i.e. file://) to a filesystem path.
 * Marked as unsafe due to potential buffer overflow. Use string_from_file_uri() instead.
 *
 * @param uri The file URI to decode.
 * @param out A buffer to hold the decoded file path.
 * @param capacity The max capacity of the buffer.
 * @returns True on success; otherwise false.
 */
NAPI b8 string_from_file_uri_unsafe(const char *uri, char *out, u64 capacity);

/**
 * @brief Attempts to extract an array length from a given string. Ex: a string of sampler2D[4] will return True and set out_length to 4.
 * @param str The string to examine.
 * @param out_length A pointer to hold the length, if extracted successfully.
 * @returns True if an array length was found and parsed; otherwise false.
 */
NAPI b8 string_parse_array_length(const char *str, u32 *out_length);

NAPI b8 string_line_get(const char *src_str, u16 max_line_length, u32 start_from, char **out_buffer, u32 *out_line_length, u8 *out_addl_advance);

/** Indicates if provided codepoint is lower-case. Regular ASCII and western European high-ascii characters only. */
NAPI b8 codepoint_is_lower(i32 codepoint);
/** Indicates if provided codepoint is upper-case. Regular ASCII and western European high-ascii characters only. */
NAPI b8 codepoint_is_upper(i32 codepoint);
/** Indicates if provided codepoint is alpha-numeric. Regular ASCII and western European high-ascii characters only. */
NAPI b8 codepoint_is_alpha(i32 codepoint);
/** Indicates if provided codepoint is numeric. Regular ASCII and western European high-ascii characters only. */
NAPI b8 codepoint_is_numeric(i32 codepoint);
/** Indicates if the given codepoint is considered to be a space. Includes ' ', \f \r \n \t and \v. */
NAPI b8 codepoint_is_space(i32 codepoint);

/**
 * Converts string in-place to uppercase. Regular ASCII and western European high-ascii characters only.
 */
NAPI void string_to_lower(char *str);
/**
 * Converts string in-place to uppercase. Regular ASCII and western European high-ascii characters only.
 */
NAPI void string_to_upper(char *str);

#define SPACES "                                                                "

// ----------------------
// NString implementation
// ----------------------

#define NSTRING_DEFAULT_BUF_SIZE 20

/**
 * @brief A nstring is a managed string for higher-level logic to use. It is
 * safer and, in some cases quicker than a typical cstring because it maintains
 * length/allocation information and doesn't have to use strlen on most of its
 * internal operations.
 */
typedef struct nstring {
	/** @brief The current length of the string in bytes. This is _not_ character length! */
	u32 length;
	/** @brief The amount of currently allocated memory. Always accounts for a null terminator. */
	u32 allocated;
	/**
	 * @brief The raw string data. All data is stored as narrow strings, or multibyte.
	 * Functions that require wide strings can convert them thusly.
	 * NOTE: If data == base_buffer, then no allocation exists.
	 */
	char *data;

	// For short strings, just use this instead of a fresh allocation.
	char base_buffer[NSTRING_DEFAULT_BUF_SIZE];
} nstring;

NAPI nstring nstring_create(void);
NAPI nstring nstring_from_cstring(const char *src);
NAPI nstring nstring_duplicate(nstring src);
NAPI void nstring_dstroy(nstring *string);

/**
 * @brief Allocates and returns new c-string with the contents of the given nstring.
 *
 * NOTE: Returns allocated "" on empty, which still must be freed.
 *
 * @returns Newly-allocated c-string with the contents of the given nstring.
 */
NAPI char *nstring_cstr(nstring src);

/**
 * @brief Indicates if nstrings a and b are the same. Case-sensitive.
 */
NAPI b8 nstrings_equal(nstring a, nstring b);
/**
 * @brief Indicates if nstrings a and b are the same. Case-insensitive.
 */
NAPI b8 nstrings_equali(nstring a, nstring b);

/**
 * @brief Indicates if the content of nstring a and c-string b are the same. Case-sensitive.
 */
NAPI b8 nstring_cstr_equal(nstring a, const char *b);
/**
 * @brief Indicates if the content of nstring a and c-string b are the same. Case-sensitive.
 */
NAPI b8 nstring_cstr_equali(nstring a, const char *b);

/**
 * @brief Returns the length of the provided nstring's content in bytes.
 * NOTE: For strings containing multibyte characters, use nstring_utf8_length() instead.
 */
NAPI u32 nstring_length(nstring string);
/**
 * @brief Returns the length of the provided nstring's content in characters (not bytes!), including multibyte characters.
 */
NAPI u32 nstring_utf8_length(nstring string);

/**
 * @brief Gets the index of the first occurance of char c within the given nstring. -1 if not found.
 */
NAPI i32 nstring_index_of_char(nstring string, char c);
/**
 * @brief Gets the index of the first occurance of nstring text within the given nstring. -1 if not found.
 */
NAPI i32 nstring_index_of_nstring(nstring string, nstring text);
/**
 * @brief Gets the index of the first occurance of c-string text within the given nstring. -1 if not found.
 */
NAPI i32 nstring_index_of_cstr(nstring string, const char *text);

/**
 * @brief Appends raw data to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_data(nstring string, const void *data, u32 length);

/**
 * @brief Appends the content of the provided c-string to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_cstr(nstring string, const char *s);
/**
 * @brief Appends the content of the provided nstring "other" to and returns a copy of the given nstring "string".
 * Original string not modified.
 */
NAPI nstring nstring_append_nstring(nstring string, nstring other);

/**
 * @brief Appends the provided char to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_char(nstring string, char c);
/**
 * @brief Appends "true" or "false" to and returns a copy of the given nstring.
 */
NAPI nstring nstring_append_bool(nstring string, b8 b);

/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_i8(nstring string, i8 i);
/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_i16(nstring string, i16 i);
/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_i32(nstring string, i32 i);
/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_i64(nstring string, i64 i);

/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_u8(nstring string, u8 u);
/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_u16(nstring string, u16 u);
/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_u32(nstring string, u32 u);
/**
 * @brief Appends the string representation of the provided number to and returns a copy of the given nstring.
 * Original string not modified.
 */
NAPI nstring nstring_append_u64(nstring string, u64 u);

/**
 * @brief Appends the string representation of the provided floating-point number to and returns a copy of the given nstring.
 * Original string not modified. NOTE: this function truncates the float value instead of rounding it.
 */
NAPI nstring nstring_append_f32(nstring string, f32 f, u8 decimal_places);
/**
 * @brief Appends the string representation of the provided floating-point number to and returns a copy of the given nstring.
 * Original string not modified. NOTE: this function truncates the float value instead of rounding it.
 */
NAPI nstring nstring_append_f64(nstring string, f64 f, u8 decimal_places);

/**
 * @brief Performs a left trim on and returns a copy of the given string.
 * Original string not modified.
 */
NAPI nstring nstring_ltrim(nstring string);
/**
 * @brief Performs a right trim on and returns a copy of the given string.
 * Original string not modified.
 */
NAPI nstring nstring_rtrim(nstring string);
/**
 * @brief Performs both a left and a right trim on and returns a copy of the given string.
 * Original string not modified.
 */
NAPI nstring nstring_trim(nstring string);
/**
 * @brief Returns a substring of the orignal string provided as a copy. Start and length are
 * automatically bounds checked and clamped to a valid range.
 * Original string not modified.
 */
NAPI nstring nstring_substr(nstring string, u32 start, u32 length);

/**
 * @brief Performs string formatting against the given format string and parameters.
 *
 * Accepts custom format options:
 *   Vector types - %V#[D][.N], where # is number of elements, D optionally converts radians
 *     to degrees before printing, and .N is the number of places after the decimal point, clamped to 8.
 *     Ex: %V3D.4 displays a vec3, converts to degrees and uses 4 decimal places.
 *   NNames - %n, pass a nname argument and nname_string_get is called automatically.
 *   NStrings - %N, pass a nstring argument and nstring_cstr is called automatically.
 *
 * @param fmt The format string to use for the operation
 * @param ... The format arguments.
 * @returns The newly-formatted nstring.
 */
NAPI nstring nstring_format(const char *fmt, ...);