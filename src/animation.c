#include "animation.h"
#include <math.h>
void motion_place(Motion *m,float x,float y,float w,float a){
    *m=(Motion){.x=x,.y=y,.w=w,.a=a,.tx=x,.ty=y,.tw=w,.ta=a,.visible=true};
}
void motion_target(Motion *m,float x,float y,float w,float a){m->tx=x;m->ty=y;m->tw=w;m->ta=a;}
static void spring(float *value,float *velocity,float target,float dt){
    /* Closed-form critically damped spring; no overshoot after a slow frame. */
    const float speed=18;
    float offset=*value-target,j=*velocity+speed*offset,decay=expf(-speed*dt);
    *value=target+(offset+j*dt)*decay;*velocity=(*velocity-speed*j*dt)*decay;
}
void motion_step(Motion *m,float dt){
    if(!m->visible)return;
    if(m->delay>0){m->delay-=dt;if(m->delay>0)return;dt=-m->delay;m->delay=0;}
    spring(&m->x,&m->vx,m->tx,dt);spring(&m->y,&m->vy,m->ty,dt);
    spring(&m->w,&m->vw,m->tw,dt);spring(&m->a,&m->va,m->ta,dt);
    m->pulse=fmaxf(0,m->pulse-dt*3);
}
