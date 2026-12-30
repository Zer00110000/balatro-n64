#ifndef BALATRO_ANIMATION_H
#define BALATRO_ANIMATION_H
#include <stdbool.h>
/* Per-card springs keep identity across sorting, draws and state changes. */
typedef struct {
    float x,y,w,a,vx,vy,vw,va,tx,ty,tw,ta,delay,pulse;
    bool visible;
} Motion;
void motion_place(Motion *m,float x,float y,float width,float angle);
void motion_target(Motion *m,float x,float y,float width,float angle);
void motion_step(Motion *m,float dt);
#endif
