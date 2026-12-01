/* Native glibc RPC worker for Samsung BD-JM51. */
#include "bd_audio_ring.h"
extern int IMtkPb_Snd_Init(void),IMtkPb_Snd_Terminate(void),IMtkPb_Snd_Open(unsigned*,unsigned char),IMtkPb_Snd_Close(unsigned),IMtkPb_Snd_Play(unsigned),IMtkPb_Snd_Stop(unsigned),IMtkPb_Snd_SendClip(unsigned,const void*,unsigned,unsigned),IMtkPb_Snd_GetBufferRemainingDataLen(unsigned,unsigned*);
typedef struct { unsigned type,channels,rate; unsigned short align,reserved; unsigned bits; unsigned char endian,pad[3]; } SoundParameter;
extern int IMtkPb_Snd_SetParameter(unsigned,const SoundParameter *);
_Static_assert(sizeof(SoundParameter)==24,"ABI");
static const SoundParameter fmt={1,2,7,255,0,2,0,{0,0,0}};
extern int open(const char*,int,...),close(int),munmap(void*,unsigned),getppid(void),usleep(unsigned),printf(const char*,...),fflush(void*);
extern void *mmap(void*,unsigned,int,int,int,long);
static BD_Ring *ring;static short pcm[BD_FRAMES*2];static unsigned tag,empty,zeros;
static long sc(long n,long a,long b,long c){register long r0 __asm__("r0")=a,r1 __asm__("r1")=b,r2 __asm__("r2")=c,r7 __asm__("r7")=n;__asm__ volatile("svc 0":"+r"(r0):"r"(r1),"r"(r2),"r"(r7):"memory","cc");return r0;}
static unsigned ms(void){long t[2];if(sc(263,1,(long)t,0))return 0;return (unsigned)t[0]*1000u+(unsigned)t[1]/1000000u;}
static int send(unsigned ch){unsigned r=LOAD(&ring->read_seq),w=LOAD(&ring->write_seq);if(w-r>BD_SLOTS)return -1;if(w!=r){for(unsigned i=0;i<BD_FRAMES*2;i++)pcm[i]=ring->pcm[r%BD_SLOTS][i];STORE(&ring->read_seq,r+1);}else{empty++;for(unsigned i=0;i<BD_FRAMES*2;i++)pcm[i]=0;}return IMtkPb_Snd_SendClip(ch,pcm,sizeof pcm,++tag);}
int main(int argc,char**argv){int fd,parent=getppid(),init=0,opened=0,play=0,rc=1;unsigned ch=~0u,n=0,last=0,old=~0u,log=0;if(argc!=2||parent<=1)return 1;fd=open(argv[1],2);if(fd<0)return 1;ring=mmap(0,sizeof *ring,3,1,fd,0);close(fd);if(ring==(void*)-1)return 1;if(ring->magic!=BD_MAGIC)goto out;
if(IMtkPb_Snd_Init())goto out;init=1;if(IMtkPb_Snd_Open(&ch,0)||ch>=8)goto out;opened=1;if(IMtkPb_Snd_SetParameter(ch,&fmt))goto out;
for(int i=0;i<3;i++){for(int j=0;j<50&&LOAD(&ring->write_seq)==LOAD(&ring->read_seq)&&!LOAD(&ring->stop);j++)usleep(1000);if(LOAD(&ring->stop)||send(ch))goto out;}
if(IMtkPb_Snd_Play(ch))goto out;play=1;last=log=ms();STORE(&ring->ready,1);printf("BD worker: streaming ready\n");fflush(0);
while(!LOAD(&ring->stop)&&getppid()==parent){if(IMtkPb_Snd_GetBufferRemainingDataLen(ch,&n)||n>200000)goto out;unsigned t=ms();if(n!=old){old=n;last=t;}if(t-last>1500)goto out;if(!n)zeros++;if(n<=11520&&send(ch))goto out;if(t-log>=5000){printf("BD worker: clips=%u empty=%u zero=%u queue=%u\n",tag,empty,zeros,n);fflush(0);log=t;}usleep(2000);}rc=0;
out:if(play&&IMtkPb_Snd_Stop(ch))rc=1;if(opened&&IMtkPb_Snd_Close(ch))rc=1;if(init&&IMtkPb_Snd_Terminate())rc=1;if(rc)STORE(&ring->failed,1);printf("BD worker: exit=%d clips=%u empty=%u zero=%u\n",rc,tag,empty,zeros);fflush(0);munmap(ring,sizeof *ring);return rc;}
