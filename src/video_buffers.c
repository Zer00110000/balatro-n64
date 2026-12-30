/* Keep framebuffer storage outside the general heap. Otherwise temporary
 * font/audio allocations can split a freed 640x480 buffer while in 320 mode,
 * leaving enough total memory but no contiguous block on the way back. */
#include <libdragon.h>
static uint8_t pixels[2][640*480*2] __attribute__((aligned(64)));
static unsigned next_buffer;
extern surface_t __real_surface_alloc(tex_format_t,uint16_t,uint16_t);
surface_t __wrap_surface_alloc(tex_format_t format,uint16_t w,uint16_t h){
    if(format==FMT_RGBA16&&((w==640&&h==480)||(w==320&&h==240))){
        void *buffer=UncachedAddr(pixels[next_buffer++&1]);
        return surface_make_linear(buffer,format,w,h);
    }
    return __real_surface_alloc(format,w,h);
}
