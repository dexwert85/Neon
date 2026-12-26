#include <stdio.h>
#include <memory/memory.h>
#include <core/logger.h>

int main(int argc, char *argv[]) {
    memory_system_config config;
    config.total_alloc_size = 4000;
    memory_system_init(config);

    printf("Hello, World\n");

    int *x = (int*)nalloc(sizeof(int), MEMORY_TAG_ARRAY);
    nfree(x);

    char *str = get_memory_usage_str();

    printf(str);

    NTRACE("trace");
    NINFO("info");
    NWARN("warn");
    NDEBUG("debug");
    NERROR("error");

    nfree(str);

    memory_system_shutdown();
    return 0;
}
