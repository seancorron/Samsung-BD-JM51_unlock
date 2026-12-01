/* Samsung PCM-clock adapter for Chocolate Doom OPL. GPL-2.0-or-later.
 * All calls serialized by the enclosing sound mixer mutex. */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "opl.h"
#include "opl3.h"
static opl3_chip chip;
static unsigned rate=48000;
static uint64_t now;
static int paused;
struct cb {uint64_t due; opl_callback_t fn; void *arg;};
static struct cb *q; static size_t n,cap;
void OPL_SetSampleRate(unsigned r){rate=r;}
opl_init_result_t OPL_Init(unsigned port){(void)port;now=0;paused=0;n=0;OPL3_Reset(&chip,rate);return OPL_INIT_OPL3;}
void OPL_Shutdown(void){free(q);q=NULL;n=cap=0;}
void OPL_WriteRegister(int r,int v){OPL3_WriteRegBuffered(&chip,r,v);}
void OPL_InitRegisters(int opl3){int r;for(r=0x40;r<=0x55;r++)OPL_WriteRegister(r,0x3f);for(r=0x60;r<=0xf5;r++)OPL_WriteRegister(r,0);for(r=1;r<0x40;r++)OPL_WriteRegister(r,0);OPL_WriteRegister(4,0x60);OPL_WriteRegister(4,0x80);OPL_WriteRegister(1,0x20);if(opl3){OPL_WriteRegister(0x105,1);for(r=0x40;r<=0x55;r++)OPL_WriteRegister(r|256,0x3f);for(r=0x60;r<=0xf5;r++)OPL_WriteRegister(r|256,0);for(r=1;r<0x40;r++)OPL_WriteRegister(r|256,0);}OPL_WriteRegister(8,0x40);if(opl3)OPL_WriteRegister(0x105,1);}
/* Clock units are microseconds times sample rate; exact per-sample advance. */
void OPL_SetCallback(uint64_t us,opl_callback_t fn,void *arg){if(n==cap){size_t c=cap?cap*2:32;void *p=realloc(q,c*sizeof *q);if(!p){fprintf(stderr,"BD OPL: callback allocation failed\n");return;}q=p;cap=c;}size_t i=n++;uint64_t due=now+us*rate;while(i&&q[i-1].due>due){q[i]=q[i-1];i--;}q[i]=(struct cb){due,fn,arg};}
void OPL_ClearCallbacks(void){n=0;}
void OPL_AdjustCallbacks(float factor){if(factor<=0)return;for(size_t i=0;i<n;i++)q[i].due=now+(uint64_t)((q[i].due>now?q[i].due-now:0)*factor);}
void OPL_Lock(void){} void OPL_Unlock(void){}
void OPL_SetPaused(int p){paused=p;}
void bd_opl_sample(int16_t *s){if(!paused){unsigned guard=0;while(n&&q[0].due<=now&&guard++<4096){struct cb c=q[0];for(size_t i=1;i<n;i++)q[i-1]=q[i];n--;c.fn(c.arg);}now+=1000000;}OPL3_GenerateResampled(&chip,s);}
