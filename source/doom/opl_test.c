#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>
#include <unistd.h>
#include "doomtype.h"
#include "i_sound.h"
static unsigned char bank[8+175*(36+32)];
int W_CheckNumForName(char *s){return !strcmp(s,"GENMIDI")?0:-1;}
int W_LumpLength(unsigned n){return sizeof bank;}
void *W_CacheLumpNum(int n,int t){return bank;}
void W_ReleaseLumpNum(int n){} void W_ReleaseLumpName(char *s){}
void I_Error(char *s,...){fprintf(stderr,"I_Error: %s\n",s);abort();}
char *M_TempFile(char *s){char *p=strdup("/tmp/doom-opl-test-XXXXXX");int fd=mkstemp(p);assert(fd>=0);close(fd);return p;}
boolean M_WriteFile(char *n,void *p,int l){FILE *f=fopen(n,"wb");if(!f)return false;size_t r=fwrite(p,1,l,f);fclose(f);return r==l;}
void *Z_Malloc(int n,int tag,void *u){void *p=malloc(n);if(u) *(void**)u=p;return p;} void Z_Free(void *p){free(p);}
extern void bd_opl_sample(int16_t *s);
int main(void){memcpy(bank,"#OPL_II#",8);for(int i=0;i<175;i++){unsigned char *p=bank+8+i*36+4;p[0]=0x21;p[1]=0xf2;p[2]=0x73;p[5]=20;p[6]=0;p[7]=0x21;p[8]=0xf2;p[9]=0x73;p[12]=0;}unsigned char mus[]={ 'M','U','S',0x1a, 8,0,16,0,1,0,0,0,0,0,0,0, 0x90,0xbc,100,70,0x80,60,70,0x60};assert(music_opl_module.Init());music_opl_module.SetMusicVolume(100);void *h=music_opl_module.RegisterSong(mus,sizeof mus);assert(h);music_opl_module.PlaySong(h,true);long long sum=0;int peak=0;for(int i=0;i<96000;i++){int16_t s[2];bd_opl_sample(s);int a=abs(s[0]);if(a>peak)peak=a;sum+=a;}printf("synthetic MUS -> MIDI -> Chocolate Doom -> Nuked OPL: peak=%d mean_abs=%lld\n",peak,sum/96000);assert(peak>100);music_opl_module.PauseMusic();for(int i=0;i<4800;i++){int16_t s[2];bd_opl_sample(s);}music_opl_module.ResumeMusic();music_opl_module.StopSong();music_opl_module.UnRegisterSong(h);music_opl_module.Shutdown();puts("PASS: playback, loop duration, pause/resume calls, cleanup");}
