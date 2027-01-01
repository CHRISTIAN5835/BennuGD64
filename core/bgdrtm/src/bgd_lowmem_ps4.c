/* Keep language-visible PS4 buffers addressable by Bennu's 32-bit POINTER. */

#include <stdint.h>
#include <sys/mman.h>

#include "bgd_lowmem_ps4.h"

void * bgd_lowmem_ps4_map( size_t size )
{
    /* Reuse the low address range after unmap instead of advancing forever. */
    const uintptr_t low_hint = 0x10000000u;
    const size_t page = 16384;
    void * map = mmap( ( void * ) low_hint, size,
                       PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANON, -1, 0 );

    if ( map == MAP_FAILED )
        return NULL;
    if ( ( uintptr_t ) map + size - 1 > UINT32_MAX )
    {
        munmap( map, size );
        return NULL;
    }

    return map;
}

void bgd_lowmem_ps4_unmap( void * ptr, size_t size )
{
    munmap( ptr, size );
}
