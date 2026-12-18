#include <stdint.h>

#if defined(__i386__)
#define SHIM_ABI __attribute__((cdecl, regparm(0)))
#elif defined(__x86_64__)
#define SHIM_ABI __attribute__((sysv_abi))
#else
#define SHIM_ABI
#endif

SHIM_ABI void shim_record(int caller, uint32_t fn, uint32_t index, const char *data, uint32_t size);
SHIM_ABI void shim_probe(unsigned fn, unsigned field, unsigned value);
SHIM_ABI void shim_layout(const char *name, unsigned value);
SHIM_ABI void shim_clear(void *data, unsigned size);
