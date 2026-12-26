#include <memory/memory.h>
#include <debug/assert.h>
#include <core/defines.h>
#include <core/logger.h>
#include <memory/allocators/dynamic_allocator.h>
#include <platform/platform.h>
#include <strings/string.h>
#include <string.h>

// NOTE: If this is disabled, C11 must be used to enable aligned_alloc.
#define N_USE_CUSTOM_MEMORY_ALLOCATOR 1

#if !N_USE_CUSTOM_MEMORY_ALLOCATOR
#	if _MSC_VER
#		include <malloc.h>
#		define naligned_alloc _aligned_malloc
#		define naligned_free _aligned_free
#	else
#		include <stdlib.h>
#		define naligned_alloc(size, alignment) aligned_alloc(alignment, size)
#		define naligned_free free
#	endif
#endif
struct memory_stats {
	u64 total_allocated;
	u64 tagged_allocations[MEMORY_TAG_MAX_TAGS];
	u64 new_tagged_allocations[MEMORY_TAG_MAX_TAGS];
	u64 new_tagged_deallocations[MEMORY_TAG_MAX_TAGS];
};

static const char *memory_tag_strings[MEMORY_TAG_MAX_TAGS] = {
	"UNKNOWN    ",
	"ARRAY      ",
	"LINEAR_ALLC",
	"POOL_ALLOC ",
	"DARRAY     ",
	"DICT       ",
	"RING_QUEUE ",
	"BST        ",
	"STRING     ",
	"NSTRING    ",
	"ENGINE     ",
	"JOB        ",
	"TEXTURE    ",
	"MAT_INST   ",
	"RENDERER   ",
	"GAME       ",
	"TRANSFORM  ",
	"BIN_STR_TBL",
	"BINARY_DATA",
	"SCENE      ",
	"RESOURCE   ",
	"METAL      ",
	"GPU_LOCAL  ",
	"BITMAP_FONT",
	"SYSTEM_FONT",
	"KEYMAP     ",
	"HASHTABLE  ",
	"UI         ",
	"AUDIO      ",
	"REGISTRY   ",
	"PLUGIN     ",
	"PLATFORM   ",
	"SERIALIZER ",
	"ASSET      ",
	"EDITOR     "};

typedef struct memory_system_state {
	memory_system_config config;
	struct memory_stats stats;
	u64 alloc_count;
	u64 allocator_memory_requirement;
	dynamic_allocator allocator;
	void *allocator_block;
	// A mutex for allocations/frees
	// kmutex allocation_mutex;
} memory_system_state;

// Pointer to system state.
static memory_system_state *state_ptr;

b8 memory_system_init(memory_system_config config) {
#if N_USE_CUSTOM_MEMORY_ALLOCATOR
	// The amount needed by the system state.
	u64 state_memory_requirement = sizeof(memory_system_state);

	// Figure out how much space the dynamic allocator needs.
	u64 alloc_requirement = 0;
	dynamic_allocator_create(config.total_alloc_size, &alloc_requirement, 0, 0);

	// Call the platform allocator to get the memory for the whole system, including the state.
	// TODO: memory alignment
	void *block = platform_allocate(state_memory_requirement + alloc_requirement, true);
	if (!block) {
		NFATAL("Memory system allocation failed and the system cannot continue.");
		return false;
	}

	// The state is in the first part of the massive block of memory.
	state_ptr = (memory_system_state *)block;
	state_ptr->config = config;
	state_ptr->alloc_count = 0;
	state_ptr->allocator_memory_requirement = alloc_requirement;
	nzero_memory(&state_ptr->stats, sizeof(state_ptr->stats));
	// The allocator block is in the same block of memory, but after the state.
	state_ptr->allocator_block = ((void *)block + state_memory_requirement);

	if (!dynamic_allocator_create(
			config.total_alloc_size,
			&state_ptr->allocator_memory_requirement,
			state_ptr->allocator_block,
			&state_ptr->allocator)) {
		NFATAL("Memory system is unable to setup internal allocator. Application cannot continue.");
		return false;
	}
#else
	u64 size = get_aligned(sizeof(memory_system_state), 16);
	state_ptr = naligned_alloc(size, 16);
	nzero_memory(state_ptr, sizeof(memory_system_state));
	state_ptr->config = config;
	state_ptr->alloc_count = 0;
	state_ptr->allocator_memory_requirement = 0;
#endif

	// Create allocation mutex
	// if (!kmutex_create(&state_ptr->allocation_mutex)) {
	// 	NFATAL("Unable to create allocation mutex!");
	// 	return false;
	// }

	f32 amount = 0;
	const char *unit = get_unit_for_size(config.total_alloc_size, &amount);

	NINFO("Memory system successfully allocated %.2f%s of memory.", amount, unit);
	return true;
}

void memory_system_shutdown(void) {
	if (state_ptr) {
		// Destroy allocation mutex
		// kmutex_destroy(&state_ptr->allocation_mutex);

#if N_USE_CUSTOM_MEMORY_ALLOCATOR
		dynamic_allocator_destroy(&state_ptr->allocator);
		// Free the entire block.
		platform_free(state_ptr, false, state_ptr->allocator_memory_requirement + sizeof(memory_system_state));
#else
		naligned_free(state_ptr);
#endif
	}
	state_ptr = 0;
}

void *_nalloc(u64 size, memory_tag tag, const char *file, u32 line) {
	return _nalloc_aligned(size, 1, tag, file, line);
}

void *_nalloc_aligned(u64 size, u16 alignment, memory_tag tag, const char *file, u32 line) {
	NASSERT_MSG(size, "nalloc_aligned requires a nonzero size.");
	if (tag == MEMORY_TAG_UNKNOWN) {
		NWARN("nalloc_aligned called using MEMORY_TAG_UNKNOWN. Re-class this allocation.");
	}

	// alignment = KMAX(alignment, 8);
	u64 aligned_size = get_aligned(size, alignment);

	// Either allocate from the system's allocator or the OS. The latter shouldn't ever
	// really happen.
	void *block = 0;
	if (state_ptr) {
		// Make sure multithreaded requests don't trample each other.
		// if (!kmutex_lock(&state_ptr->allocation_mutex)) {
		// 	NFATAL("Error obtaining mutex lock during allocation.");
		// 	return 0;
		// }

		// Track aligned alloc offset as part of size.
		state_ptr->stats.total_allocated += aligned_size;
		state_ptr->stats.tagged_allocations[tag] += aligned_size;
		state_ptr->stats.new_tagged_allocations[tag] += aligned_size;
		state_ptr->alloc_count++;

#if N_USE_CUSTOM_MEMORY_ALLOCATOR
		block = dynamic_allocator_allocate_aligned(&state_ptr->allocator, size, alignment, (u8)tag, file, line);
#else
		block = naligned_alloc(size, alignment);
#endif
		// kmutex_unlock(&state_ptr->allocation_mutex);
	} else {
		// If the system is not up yet, warn about it but give memory for now.
		// printf("Warning: nalloc_aligned called before the memory system is initialized.");
		// TODO: Memory alignment
		block = platform_allocate(size, false);
	}

	if (block) {
		nzero_memory(block, size);
		return block;
	}

	NFATAL("nalloc_aligned failed to allocate successfully.");
	return 0;
}

void nalloc_report(u64 size, memory_tag tag) {
	// Make sure multithreaded requests don't trample each other.
	// if (!kmutex_lock(&state_ptr->allocation_mutex)) {
	// 	NFATAL("Error obtaining mutex lock during allocation reporting.");
	// 	return;
	// }
	state_ptr->stats.total_allocated += size;
	state_ptr->stats.tagged_allocations[tag] += size;
	state_ptr->stats.new_tagged_allocations[tag] += size;
	state_ptr->alloc_count++;
	// kmutex_unlock(&state_ptr->allocation_mutex);
}

void *_nrealloc(void *block, u64 new_size, memory_tag tag, const char *filename, u32 line) {
	/* if (block) {
		validate_block(block);
	} */
	return _nrealloc_aligned(block, new_size, 1, tag, filename, line);
}

void *_nrealloc_aligned(void *block, u64 new_size, u16 alignment, memory_tag tag, const char *filename, u32 line) {
	// TODO: keep the original allocation file/line too?

#if N_USE_CUSTOM_MEMORY_ALLOCATOR
	u64 osize = 0;
	u16 oalignment = 0;
	u8 otag = MEMORY_TAG_UNKNOWN;
	if (block) {
		dynamic_allocator_get_size_alignment(&state_ptr->allocator, block, &osize, &oalignment, &otag);
		// Ensure alignment is the same. Original alignment of 0 means there was no previous allocation
		// and this check can be skipped.
		if (oalignment != 0 && oalignment != alignment) {
			NFATAL("Alignment mismatch on reallocate - likely means memory corruption. Alignment of new allocation must match the original allocation.");
			return 0;
		}
	}
#endif

	void *new_block = _nalloc_aligned(new_size, alignment, tag, filename, line);
	if (block && new_block) {
		ncopy_memory(new_block, block, osize);
		nfree_aligned(block);
	}
	return new_block;
}

void nrealloc_report(u64 old_size, u64 new_size, memory_tag tag) {
	nfree_report(old_size, tag);
	nalloc_report(new_size, tag);
}

void nfree(const void *block) {
	nfree_aligned(block);
}

void nfree_aligned(const void *block) {
	if (!block) {
		// Don't treat this as an error anymore, just roll with it.
		/* NFATAL("%s tried to free null block of memory. Check application logic.", __FUNCTION__); */
		return;
	}
	if (state_ptr) {
		// Make sure multithreaded requests don't trample each other.
		// if (!kmutex_lock(&state_ptr->allocation_mutex)) {
		// 	NFATAL("Unable to obtain mutex lock for free operation. Heap corruption is likely.");
		// 	return;
		// }

		/* size = get_aligned(size, alignment); */

#if N_USE_CUSTOM_MEMORY_ALLOCATOR
		u64 osize = 0;
		u16 oalignment = 0;
		u8 otag;
		dynamic_allocator_get_size_alignment(&state_ptr->allocator, block, &osize, &oalignment, &otag);

#endif
		u64 aligned_size = get_aligned(osize, oalignment);

		state_ptr->stats.total_allocated -= aligned_size;
		state_ptr->stats.tagged_allocations[otag] -= aligned_size;
		state_ptr->stats.new_tagged_deallocations[otag] += aligned_size;
		state_ptr->alloc_count--;
#if N_USE_CUSTOM_MEMORY_ALLOCATOR
		b8 result = dynamic_allocator_free_aligned(&state_ptr->allocator, block, otag);
#else
		naligned_free(block);
		b8 result = true;
#endif

		// kmutex_unlock(&state_ptr->allocation_mutex);

		// If the free failed, it's possible this is because the allocation was made
		// before this system was started up. Since this absolutely should be an exception
		// to the rule, try freeing it on the platform level. If this fails, some other
		// brand of skulduggery is afoot, and we have bigger problems on our hands.
		if (!result) {
			// TODO: Memory alignment
			platform_free(block, false, osize);
		}
	} else {
		// TODO: Memory alignment
		platform_free(block, false, 0);
	}
}

void nfree_report(u64 size, memory_tag tag) {
	// Make sure multithreaded requests don't trample each other.
	// if (!kmutex_lock(&state_ptr->allocation_mutex)) {
	// 	NFATAL("Error obtaining mutex lock during allocation reporting.");
	// 	return;
	// }
	state_ptr->stats.total_allocated -= size;
	state_ptr->stats.tagged_allocations[tag] -= size;
	state_ptr->stats.new_tagged_deallocations[tag] += size;
	state_ptr->alloc_count--;
	// kmutex_unlock(&state_ptr->allocation_mutex);
}

b8 memory_get_size_alignment(void *block, u64 *out_size, u16 *out_alignment, memory_tag *out_tag) {
	// if (!kmutex_lock(&state_ptr->allocation_mutex)) {
	// 	NFATAL("Error obtaining mutex lock during kmemory_get_size_alignment.");
	// 	return false;
	// }
#if N_USE_CUSTOM_MEMORY_ALLOCATOR
	b8 result = dynamic_allocator_get_size_alignment(&state_ptr->allocator, block, out_size, out_alignment, (u8 *)out_tag);
#else
	*out_size = 0;
	*out_alignment = 1;
	b8 result = true;
#endif
	// kmutex_unlock(&state_ptr->allocation_mutex);
	return result;
}

void *nzero_memory(void *block, u64 size) {
	return nset_memory(block, 0, size);
}

void *ncopy_memory(void *dest, const void *source, u64 size) {
#if 0
	u8 *d = (u8 *)dest;
	const u8 *s = (const u8 *)source;

	/* If the pointers have the same alignment, align them first. */
	if ((((u64)d ^ (u64)s) & (sizeof(u64) - 1)) == 0) {
		while (((u64)d & (sizeof(u64) - 1)) && size) {
			*d++ = *s++;
			--size;
		}

		u64 *dw = (u64 *)d;
		const u64 *sw = (const u64 *)s;

		while (size >= sizeof(u64)) {
			*dw++ = *sw++;
			size -= sizeof(u64);
		}

		d = (unsigned char *)dw;
		s = (const unsigned char *)sw;
	}

	while (size--) {
		*d++ = *s++;
	}

	return dest;
#else
	return memcpy(dest, source, size);
#endif
}

void *nset_memory(void *dest, i32 value, u64 size) {
#if 0
	u8 *d = (u8 *)dest;
	u8 v = (u8)value;

	/* Align to machine word. */
	while (((u64)d & (sizeof(u64) - 1)) && size) {
		*d++ = v;
		--size;
	}

	if (size >= sizeof(u64)) {
		u64 pattern = v;

		pattern |= pattern << 8;
		pattern |= pattern << 16;

#	if UINTPTR_MAX > 0xFFFFFFFFu
		pattern |= pattern << 32;
#	endif

		u64 *dw = (u64 *)d;

		while (size >= sizeof(u64)) {
			*dw++ = pattern;
			size -= sizeof(u64);
		}

		d = (u8 *)dw;
	}

	while (size--) {
		*d++ = v;
	}

	return dest;
#else
	return memset(dest, value, size);
#endif
}

const char *get_unit_for_size(u64 size_bytes, f32 *out_amount) {
	if (size_bytes >= GIBIBYTES(1)) {
		*out_amount = (f64)size_bytes / GIBIBYTES(1);
		return "GiB";
	} else if (size_bytes >= MEBIBYTES(1)) {
		*out_amount = (f64)size_bytes / MEBIBYTES(1);
		return "MiB";
	} else if (size_bytes >= KIBIBYTES(1)) {
		*out_amount = (f64)size_bytes / KIBIBYTES(1);
		return "KiB";
	} else {
		*out_amount = (f32)size_bytes;
		return "B";
	}
}

char *get_memory_usage_str(void) {
	char buffer[8000] = "System memory use (tagged):\n";
	/* u64 offset = strlen(buffer); */
	// Avoid strlen
	u64 offset = 0;
	for (u32 i = 0; i < 8000; ++i) {
		if (!buffer[i]) {
			break;
		}
		offset++;
	}
	for (u32 i = 0; i < MEMORY_TAG_MAX_TAGS; ++i) {
		f32 amounts[3] = {1.0f, 1.0f, 1.0f};
		const char *units[3] = {
			get_unit_for_size(state_ptr->stats.tagged_allocations[i], &amounts[0]),
			get_unit_for_size(state_ptr->stats.new_tagged_allocations[i], &amounts[1]),
			get_unit_for_size(state_ptr->stats.new_tagged_deallocations[i], &amounts[2])};

		i32 length = nsnprintf(buffer + offset, 8000 - offset, "  %s: %-7.2f %-3s [+ %-7.2f %-3s | - %-7.2f%-3s]\n",
							   memory_tag_strings[i],
							   amounts[0], units[0], amounts[1], units[1], amounts[2], units[2]);
		offset += length;
	}
	nzero_memory(&state_ptr->stats.new_tagged_allocations, sizeof(state_ptr->stats.new_tagged_allocations));
	nzero_memory(&state_ptr->stats.new_tagged_deallocations, sizeof(state_ptr->stats.new_tagged_deallocations));
	{
// Compute total usage.
#if N_USE_CUSTOM_MEMORY_ALLOCATOR
		u64 total_space = dynamic_allocator_total_space(&state_ptr->allocator);
		u64 free_space = dynamic_allocator_free_space(&state_ptr->allocator);
		u64 used_space = total_space - free_space;
#else
		u64 total_space = 0;
		// u64 free_space = 0;
		u64 used_space = 0;
#endif

		f32 used_amount = 1.0f;
		const char *used_unit = get_unit_for_size(used_space, &used_amount);

		f32 total_amount = 1.0f;
		const char *total_unit = get_unit_for_size(total_space, &total_amount);

		f64 percent_used = (f64)(used_space) / total_space;

		i32 length = nsnprintf(buffer + offset, 8000, "Total memory usage: %.2f%s of %.2f%s (%.2f%%)\n", used_amount, used_unit, total_amount, total_unit, percent_used);
		offset += length;
	}

	char *out_string = string_duplicate(buffer);
	return out_string;
}

u64 get_memory_alloc_count(void) {
	if (state_ptr) {
		return state_ptr->alloc_count;
	}
	return 0;
}

u64 get_total_memory_space(void) {
	return state_ptr ? dynamic_allocator_total_space(&state_ptr->allocator) : 0;
}
u64 get_free_memory_space(void) {
	return state_ptr ? dynamic_allocator_free_space(&state_ptr->allocator) : 0;
}
u64 get_used_memory_space(void) {
	return get_total_memory_space() - get_free_memory_space();
}

u32 pack_u8_into_u32 (u8 x, u8 y, u8 z, u8 w) {
	return (x << 24) | (y << 16) | (z << 8) | (w);
}

b8 unpack_u8_from_u32 (u32 n, u8 *x, u8 *y, u8 *z, u8 *w) {
	if (!x || !y || !z || !w) {
		return false;
	}

	*x = (n >> 24) & 0xFF;
	*y = (n >> 16) & 0xFF;
	*z = (n >> 8) & 0xFF;
	*w = n & 0xFF;

	return true;
}