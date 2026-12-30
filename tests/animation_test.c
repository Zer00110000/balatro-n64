#include "../src/animation.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void){
    Motion small,large;
    motion_place(&small,300,185,24,-.2f);large=small;
    motion_target(&small,110,181,35,.06f);motion_target(&large,110,181,35,.06f);
    for(int i=0;i<100;i++)motion_step(&small,.01f);
    for(int i=0;i<10;i++)motion_step(&large,.1f);
    assert(fabsf(small.x-large.x)<.001f&&fabsf(small.w-large.w)<.001f);
    assert(fabsf(large.x-110)<.001f&&fabsf(large.w-35)<.001f);
    motion_place(&small,0,0,30,0);small.delay=.5f;
    motion_target(&small,100,100,40,1);motion_step(&small,.2f);assert(small.x==0);
    motion_step(&small,.4f);assert(small.x>0&&small.x<100&&small.delay==0);
    puts("Spring timing and staggered dealing passed at varying frame rates.");
}
