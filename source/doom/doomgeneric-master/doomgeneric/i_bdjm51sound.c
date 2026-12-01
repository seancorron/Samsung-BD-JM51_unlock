/* Samsung BD-JM51 sound module, GPL-2.0-or-later. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <errno.h>
#include "doomtype.h"
#include "i_sound.h"
#include "w_wad.h"
#include "z_zone.h"
#include "bd_audio_ring.h"
#define VOICES 32
#define MAXCACHE 256
struct sample {int lump; unsigned len,step; unsigned char *data;};
struct voice {struct sample *s; unsigned idx,frac; int l,r;};
static struct sample cache[MAXCACHE]; static unsigned nc;
static struct voice v[VOICES]; static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static BD_Ring *ring; static pthread_t thread; static int threaded, prefix, active; static pid_t child=-1;
static char path[]="/tmp/doom-pcm-XXXXXX";
static unsigned starts;
#include "bd_music.inc"
static int clamp(int n){return n>32767?32767:n< -32768?-32768:n;}
static void mix(short *out){pthread_mutex_lock(&lock);for(unsigned i=0;i<BD_FRAMES;i++){int l=0,r=0;for(int c=0;c<VOICES;c++){struct voice *a=&v[c];if(!a->s)continue;int x=(int)a->s->data[a->idx]-128;l+=x*a->l;r+=x*a->r;a->frac+=a->s->step;a->idx+=a->frac>>16;a->frac&=65535;if(a->idx>=a->s->len)a->s=NULL;}music_mix(&l,&r);out[2*i]=clamp(l);out[2*i+1]=clamp(r);}pthread_mutex_unlock(&lock);}
static void *producer(void *unused){(void)unused;while(!LOAD(&ring->stop)&&!LOAD(&ring->failed)){unsigned w=LOAD(&ring->write_seq),r=LOAD(&ring->read_seq);if(w-r<1){mix(ring->pcm[w%BD_SLOTS]);STORE(&ring->write_seq,w+1);}else usleep(1000);}return NULL;}
static void shutdown_snd(void){if(!ring)return;STORE(&ring->stop,1);if(threaded){pthread_join(thread,NULL);threaded=0;}if(child>0){int st;int i;pid_t p=0;for(i=0;i<300;i++){p=waitpid(child,&st,WNOHANG);if(p==child||p<0)break;usleep(10000);}if(p==0)fprintf(stderr,"BD audio: worker cleanup timeout; check worker before relaunch\n");else if(p==child)fprintf(stderr,"BD audio: worker wait status=%d\n",st);child=-1;}munmap(ring,sizeof *ring);ring=NULL;unlink(path);active=0;for(unsigned i=0;i<nc;i++)free(cache[i].data);nc=0;fprintf(stderr,"BD audio: effects started=%u\n",starts);}
static boolean init_snd(boolean p){int fd;const char *worker=getenv("BDJM51_AUDIO_WORKER");prefix=p;if(!worker)worker="./doom_audio_worker";if(access(worker,X_OK)){fprintf(stderr,"BD audio: worker missing; silent fallback\n");return false;}fd=mkstemp(path);if(fd<0)return false;if(ftruncate(fd,sizeof(BD_Ring))){close(fd);unlink(path);return false;}ring=mmap(NULL,sizeof *ring,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);close(fd);if(ring==MAP_FAILED){ring=NULL;unlink(path);return false;}memset(ring,0,sizeof *ring);ring->magic=BD_MAGIC;child=fork();if(child==0){for(int i=3;i<1024;i++)close(i);setenv("LD_PRELOAD","/usr/local/lib/libimtkpbctrl_client.so",1);setenv("LD_BIND_NOW","1",1);setenv("LD_LIBRARY_PATH","/usr/local/lib:/usr/lib:/lib",1);execl(worker,worker,path,(char*)NULL);_exit(127);}if(child<0){shutdown_snd();return false;}if(pthread_create(&thread,NULL,producer,NULL)){shutdown_snd();return false;}threaded=1;for(int i=0;i<300&&!LOAD(&ring->ready)&&!LOAD(&ring->failed);i++){int st;pid_t r=waitpid(child,&st,WNOHANG);if(r==child){child=-1;break;}usleep(10000);}if(!LOAD(&ring->ready)||LOAD(&ring->failed)){fprintf(stderr,"BD audio: worker initialization failed\n");shutdown_snd();return false;}unlink(path);active=1;atexit(shutdown_snd);fprintf(stderr,"BD audio: native SFX active (20 ms PCM)\n");return true;}
static int lumpnum(sfxinfo_t *s){char name[16];if(s->link)s=s->link;snprintf(name,sizeof name,"%s%s",prefix?"ds":"",s->name);return W_CheckNumForName(name);}
static struct sample *get_sample(int lump){for(unsigned i=0;i<nc;i++)if(cache[i].lump==lump)return &cache[i];if(lump<0||nc>=MAXCACHE)return NULL;int size=W_LumpLength(lump);if(size<8||size>1048576)return NULL;unsigned char *d=W_CacheLumpNum(lump,PU_STATIC);unsigned rate=d[2]|(d[3]<<8),n=(unsigned)d[4]|((unsigned)d[5]<<8)|((unsigned)d[6]<<16)|((unsigned)d[7]<<24);struct sample *s=NULL;if(d[0]==3&&!d[1]&&rate>=4000&&rate<=48000&&n>48&&n<=(unsigned)size-8){unsigned char *p=malloc(n-32);if(p){memcpy(p,d+24,n-32);s=&cache[nc++];s->lump=lump;s->len=n-32;s->step=(rate<<16)/48000;s->data=p;}}W_ReleaseLumpNum(lump);return s;}
static void params_locked(int c,int vol,int sep){v[c].l=(254-sep)*vol/127;v[c].r=sep*vol/127;}
static void params(int c,int vol,int sep){if(c<0||c>=VOICES)return;pthread_mutex_lock(&lock);params_locked(c,vol,sep);pthread_mutex_unlock(&lock);}
static int start_snd(sfxinfo_t *s,int c,int vol,int sep){if(!active||LOAD(&ring->failed)||c<0||c>=VOICES)return -1;struct sample *p=get_sample(s->lumpnum);if(!p)return -1;pthread_mutex_lock(&lock);v[c].s=p;v[c].idx=v[c].frac=0;params_locked(c,vol,sep);pthread_mutex_unlock(&lock);starts++;return c;}
static void stop_snd(int c){if(c<0||c>=VOICES)return;pthread_mutex_lock(&lock);v[c].s=NULL;pthread_mutex_unlock(&lock);}
static boolean playing(int c){if(c<0||c>=VOICES||!active||LOAD(&ring->failed))return false;pthread_mutex_lock(&lock);int a=v[c].s!=NULL;pthread_mutex_unlock(&lock);return a;}
static void update(void){}
static void precache(sfxinfo_t *s,int n){for(int i=1;i<n;i++)get_sample(lumpnum(&s[i]));fprintf(stderr,"BD audio: cached %u effects\n",nc);}
static snddevice_t devices[]={SNDDEVICE_SB,SNDDEVICE_ADLIB,SNDDEVICE_PAS,SNDDEVICE_GUS,SNDDEVICE_WAVEBLASTER,SNDDEVICE_SOUNDCANVAS,SNDDEVICE_GENMIDI,SNDDEVICE_AWE32};
sound_module_t bd_sound_module={devices,sizeof devices/sizeof devices[0],init_snd,shutdown_snd,lumpnum,update,params,start_snd,stop_snd,playing,precache};
