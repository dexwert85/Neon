#pragma once
#include <core/defines.h>
#include <core/logger.h>

struct platform_state;

/**
 * @brief Performs platform-specific memory allocation of the given size.
 *
 * @param size The size of the allocation in bytes.
 * @param aligned Indicates if the allocation should be aligned.
 * @return A pointer to a block of allocated memory.
 */
NAPI void *platform_allocate(u64 size, b8 aligned);

/**
 * @brief Frees the given block of memory.
 *
 * @param block The block to be freed.
 * @param aligned Indicates if the block of memory is aligned.
 * @param size of the block to be freed.
 */
NAPI void platform_free(const void *block, b8 aligned, u64 size);

/**
 * @brief Performs platform-specific printing to the console of the given
 * message and log level.
 *
 * @param platform A pointer to the platform state.
 * @param message The message to be printed.
 * @param colour The colour to print the text in (if supported).
 */
NAPI void platform_console_write(struct platform_state *platform, log_level level, const char *message);