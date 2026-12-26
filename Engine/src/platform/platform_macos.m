#import <Foundation/Foundation.h>
#import <QuartzCore/QuartzCore.h>
#import <Cocoa/Cocoa.h>
#import <platform/platform.h>

void *platform_allocate(u64 size, b8 aligned) {
	(void)aligned;
	void *p = mmap(
		0,
		size,
		PROT_READ | PROT_WRITE,
		MAP_PRIVATE | MAP_ANON,
		-1,
		0);

	if (p == MAP_FAILED) {
		return 0;
	}

	return p;
}

void platform_free(const void *block, b8 aligned, u64 size) {
	(void)aligned;
	if (block) {
		munmap((void *)block, size);
	}
}

void platform_console_write(struct platform_state *platform, log_level level, const char *message) {
	(void)platform;
	// FATAL,ERROR,WARN,INFO,DEBUG,TRACE
	const char *colour_strings[] = {"0;41", "1;31", "1;33", "1;32", "1;34", "1;30"};
	printf("\033[%sm%s\033[0m", colour_strings[level], message);
}