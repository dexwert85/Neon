#pragma once
#include <core/defines.h>

// Turn on for per-allocation verification of memory. Has both a performance and memory impact,
// so only leave on when troubleshooting.
#define MEM_DEBUG_TRACE 1

// Interface for a frame allocator.
typedef struct frame_allocator_int {
	void *(*allocate)(u64 size);
	void (*free)(void *block, u64 size);
	void (*free_all)(void);
	u64 (*total_space)(void);
	u64 (*allocated)(void);
} frame_allocator_int;

/** @brief Tags to indicate the usage of memory allocations made in this system. */
typedef enum memory_tag {
	// For temporary use. Should be assigned one of the below or have a new tag created.
	MEMORY_TAG_UNKNOWN,
	MEMORY_TAG_ARRAY,
	MEMORY_TAG_LINEAR_ALLOCATOR,
	MEMORY_TAG_POOL_ALLOCATOR,
	MEMORY_TAG_DARRAY,
	MEMORY_TAG_DICT,
	MEMORY_TAG_RING_QUEUE,
	MEMORY_TAG_BST,
	MEMORY_TAG_STRING,
	MEMORY_TAG_NSTRING,
	MEMORY_TAG_ENGINE,
	MEMORY_TAG_JOB,
	MEMORY_TAG_TEXTURE,
	MEMORY_TAG_MATERIAL_INSTANCE,
	MEMORY_TAG_RENDERER,
	MEMORY_TAG_GAME,
	MEMORY_TAG_TRANSFORM,
	MEMORY_TAG_BINARY_STRING_TABLE,
	MEMORY_TAG_BINARY_DATA,
	MEMORY_TAG_SCENE,
	MEMORY_TAG_PACKAGE,
	MEMORY_TAG_METAL,
	// Representation of GPU-local/vram
	MEMORY_TAG_GPU_LOCAL,
	MEMORY_TAG_BITMAP_FONT,
	MEMORY_TAG_SYSTEM_FONT,
	MEMORY_TAG_KEYMAP,
	MEMORY_TAG_HASHTABLE,
	MEMORY_TAG_UI,
	MEMORY_TAG_AUDIO,
	MEMORY_TAG_REGISTRY,
	MEMORY_TAG_PLUGIN,
	MEMORY_TAG_PLATFORM,
	MEMORY_TAG_SERIALIZER,
	MEMORY_TAG_ASSET,
	MEMORY_TAG_EDITOR,

	MEMORY_TAG_MAX_TAGS
} memory_tag;

/** @brief The configuration for the memory system. */
typedef struct memory_system_config {
	/** @brief The total memory size in byes used by the internal allocator for this system. */
	u64 total_alloc_size;
} memory_system_config;

/**
 * @brief Initializes the memory system.
 * @param config The configuration for this system.
 */
NAPI b8 memory_system_init(memory_system_config config);

/**
 * @brief Shuts down the memory system.
 */
NAPI void memory_system_shutdown(void);

/**
 * @brief Performs a memory allocation from the host of the given size. The allocation
 * is tracked for the provided tag.
 * @param size The size of the allocation.
 * @param tag Indicates the use of the allocated block.
 * @returns If successful, a pointer to a block of allocated memory; otherwise 0.
 */
NAPI void *_nalloc(u64 size, memory_tag tag, const char *file, u32 line);

#define nalloc(size, tag) _nalloc(size, tag, __FILE__, __LINE__)

/**
 * @brief Dynamically allocates memory for the given type. Also casts to type*.
 *
 * @param type The type to be used when determining allocation size.
 * @param mem_tag The memory tag to be used for the allocation.
 */
#define NALLOC_TYPE(type, mem_tag) (type*)nalloc(sizeof(type), mem_tag)

/**
 * @brief Dynamically allocates memory for a standard C array of the given type.
 * Also casts to type*. Memory is tagged as MEMORY_TAG_ARRAY.
 *
 * @param type The type to be used when determining allocation size.
 * @param count The number of elements existing in the array.
 */
#define NALLOC_TYPE_CARRAY(type, count) (type*)nalloc(sizeof(type) * count, MEMORY_TAG_ARRAY)

/**
 * @brief Resizes the given array of the provided type, also copying the contents of the old
 * array to the new. Performs a new allocation, so the array address will be different.
 * NOTE: new_count must be greater than old_count
 */
#define NRESIZE_ARRAY(array, type, old_count, new_count)     \
	{                                                        \
		type *temp = NALLOC_TYPE_CARRAY(type, new_count);    \
		if (old_count && array) {                            \
			NCOPY_TYPE_CARRAY(temp, array, type, old_count); \
			nfree(array);                                    \
		}                                                    \
		array = temp;                                        \
	}

/**
 * @brief Performs an aligned memory allocation from the host of the given size and alignment.
 * The allocation is tracked for the provided tag. NOTE: Memory allocated this way must be freed
 * using nfree_aligned.
 * @param size The size of the allocation.
 * @param alignment The alignment in bytes.
 * @param tag Indicates the use of the allocated block.
 * @returns If successful, a pointer to a block of allocated memory; otherwise 0.
 */
NAPI void *_nalloc_aligned(u64 size, u16 alignment, memory_tag tag, const char *file, u32 line);

#define nalloc_aligned(size, alignment, tag) _nalloc_aligned(size, alignment, tag, __FILE__, __LINE__)

/**
 * @brief Reports an allocation associated with the application, but made externally.
 * This can be done for items allocated within 3rd party libraries, for example, to
 * track allocations but not perform them.
 *
 * @param size The size of the allocation.
 * @param tag Indicates the use of the allocated block.
 */
NAPI void nalloc_report(u64 size, memory_tag tag);

/**
 * @brief Performs a memory reallocation from the host of the given size, and also frees the
 * block of memory given. The reallocation is tracked for the provided tag.
 * @param block The block of memory to reallocate.
 * @param new_size The size of the new allocation (that get allocated).
 * @param tag Indicates the use of the allocated block.
 * @returns If successful, a pointer to a block of allocated memory; otherwise 0.
 */
NAPI void *_nrealloc(void *block, u64 new_size, memory_tag tag, const char *file, u32 line);

#define nrealloc(block, new_size, tag) _nrealloc(block, new_size, tag, __FILE__, __LINE__)

/**
 * @brief Dynamically reallocates memory for a standard C array of the given type.
 * Also casts to type*. Memory is tagged as MEMORY_TAG_ARRAY.
 *
 * @param block The block of memory to reallocate.
 * @param type The type to be used when determining allocation size.
 * @param new_count The number of elements in the resized array.
 */
#define NREALLOC_TYPE_CARRAY(block, type, new_count) (type*)nrealloc(block, sizeof(type) * (new_count), MEMORY_TAG_ARRAY)

/**
 * @brief Performs a memory reallocation from the host of the given size and alignment, and also frees the
 * block of memory given. The reallocation is tracked for the provided tag.
 * NOTE: Memory allocated this way must be freed using nfree_aligned.

 * @param block The block of memory to reallocate.
 * @param new_size The size of the new allocation (that get allocated).
 * @param alignment The byte alignment to be used for the reallocation.
 * @param tag Indicates the use of the allocated block.
 * @returns If successful, a pointer to a block of allocated memory; otherwise 0.
 */
NAPI void *_nrealloc_aligned(void *block, u64 new_size, u16 alignment, memory_tag tag, const char *file, u32 line);

#define nrealloc_aligned(block, alignment, new_size, tag) _nrealloc_aligned(block, new_size, alignment, tag, __FILE__, __LINE__)

/**
 * @brief Reports an allocation associated with the application, but made externally.
 * This can be done for items allocated within 3rd party libraries, for example, to
 * track allocations but not perform them.
 *
 * @param old_size The size of the old allocation.
 * @param new_size The size of the new allocation.
 * @param tag Indicates the use of the allocated block.
 */
NAPI void nrealloc_report(u64 old_size, u64 new_size, memory_tag tag);

/**
 * @brief Frees the given block, and internally untracks its size from the given tag.
 * @param block A pointer to the block of memory to be freed.
 */
NAPI void nfree(const void *block);

/**
 * @brief Frees the given block, and internally untracks its size from the given tag.
 */
NAPI void nfree_aligned(const void *block);

/**
 * @brief Reports a free associated with the application, but made externally.
 * This can be done for items allocated within 3rd party libraries, for example, to
 * track frees but not perform them.
 *
 * @param size The size in bytes.
 * @param tag The tag indicating the block's use.
 */
NAPI void nfree_report(u64 size, memory_tag tag);

/**
 * @brief Returns the size and alignment of the given block of memory.
 * NOTE: A failure result from this method most likely indicates heap corruption.
 *
 * @param block The memory block.
 * @param out_size A pointer to hold the size of the block.
 * @param out_alignment A pointer to hold the alignment of the block.
 * @return True on success; otherwise false.
 */
NAPI b8 memory_get_size_alignment(void *block, u64 *out_size, u16 *out_alignment, memory_tag *out_tag);

/**
 * @brief Zeroes out the provided memory block.
 * @param block A pointer to the block of memory to be zeroed out.
 * @param size The size in bytes to zero out.
 * @param A pointer to the zeroed out block of memory.
 */
NAPI void *nzero_memory(void *block, u64 size);

#define NZERO_TYPE(block, type) nzero_memory(block, sizeof(type));
#define NZERO_TYPE_CARRAY(block, type, count) nzero_memory(block, sizeof(type) * count);

/**
 * @brief Performs a copy of the memory at src to dst of the given size.
 * @param dst A pointer to the dstination block of memory to copy to.
 * @param src A pointer to the src block of memory to copy from.
 * @param size The amount of memory in bytes to be copied over.
 * @returns A pointer to the block of memory copied to.
 */
NAPI void *ncopy_memory(void *dst, const void *src, u64 size);

#define NCOPY_TYPE(dst, src, type) ncopy_memory(dst, src, sizeof(type))
#define NCOPY_TYPE_CARRAY(dst, src, type, count) ncopy_memory(dst, src, sizeof(type) * count)

#define KDUPLICATE_TYPE_CARRAY(dst, src, type, count)    \
	dst = NALLOC_TYPE_CARRAY(type, count);               \
	NCOPY_TYPE_CARRAY(dst, src, type, count);

/**
 * @brief Sets the bytes of memory located at dst to value over the given size.
 * @param dst A pointer to the dstination block of memory to be set.
 * @param value The value to be set.
 * @param size The size in bytes to copy over to.
 * @returns A pointer to the dstination block of memory.
 */
NAPI void *nset_memory(void *dst, i32 value, u64 size);

NAPI const char *get_unit_for_size(u64 size_bytes, f32 *out_amount);

/**
 * @brief Obtains a string containing a "printout" of memory usage, categorized by
 * memory tag. The memory should be freed by the caller.
 * @deprecated This function should be discontinued in favour of something more robust in the future.
 * @returns A pointer to a character array containing the string representation of memory usage.
 */
NAPI char *get_memory_usage_str(void);

/**
 * @brief Obtains the number of times nalloc was called since the memory system was initialized.
 * @returns The total count of allocations since the system's initialization.
 */
NAPI u64 get_memory_alloc_count(void);

NAPI u64 get_total_memory_space(void);
NAPI u64 get_free_memory_space(void);
NAPI u64 get_used_memory_space(void);

/**
 * @brief Packs the values of 4 u8s into a single u32.
 *
 * @param x The first u8 to pack.
 * @param y The second u8 to pack.
 * @param z The third u8 to pack.
 * @param w The fourth u8 to pack.
 * @returns The packed u32.
 */
NAPI u32 pack_u8_into_u32(u8 x, u8 y, u8 z, u8 w);

/**
 * @brief Attempts to unpack 4 u8s from a u32.
 *
 * @param n The u32 to extract from.
 * @param x The first u8 to extract to. Required.
 * @param y The second u8 to extract to. Required.
 * @param z The third u8 to extract to. Required.
 * @param w The fourth u8 to extract to. Required.
 * @returns True if success, otherwise false.
 */
NAPI b8 unpack_u8_from_u32(u32 n, u8 *x, u8 *y, u8 *z, u8 *w);