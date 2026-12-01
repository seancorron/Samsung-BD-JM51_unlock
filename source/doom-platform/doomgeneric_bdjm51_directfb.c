/* Samsung BD-JM51 platform backend, GPL-2.0-or-later. */
#include "doomgeneric.h"
#include "doomkeys.h"
#include "doomstat.h"
#include "m_controls.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <sys/wait.h>
static int display_in=-1,display_ack=-1,kb=-1,pad=-1;
static pid_t display_pid=-1;
static volatile sig_atomic_t quit;

static unsigned frames, maxframes;
static uint32_t start;
static unsigned char held[256], padheld[768], axisheld[6][2];
static unsigned short refs[256];
static int dropping[2], turn;
static uint32_t lastscan;
static unsigned char qkey[1024], qdown[1024];
static unsigned qread,qwrite;
extern int messageToPrint;
static void find_inputs(void);

struct event {long sec,usec; uint16_t type,code; int32_t value;};
static void cleanup(void){
 if(kb>=0){ioctl(kb,0x40044590,0);close(kb);kb=-1;}
 if(pad>=0){ioctl(pad,0x40044590,0);close(pad);pad=-1;}
 if(display_in>=0){close(display_in);display_in=-1;}
 if(display_pid>0){int st=0,done=0;for(int i=0;i<40;i++){pid_t r=waitpid(display_pid,&st,WNOHANG);if(r==display_pid||(r<0&&errno==ECHILD)){done=1;break;}struct timespec t={0,50000000};nanosleep(&t,0);}if(!done){kill(display_pid,SIGTERM);for(int i=0;i<20;i++){pid_t r=waitpid(display_pid,&st,WNOHANG);if(r==display_pid||(r<0&&errno==ECHILD)){done=1;break;}struct timespec t={0,50000000};nanosleep(&t,0);}if(!done){kill(display_pid,SIGKILL);while(waitpid(display_pid,&st,0)<0&&errno==EINTR){}}}display_pid=-1;}
 if(display_ack>=0){close(display_ack);display_ack=-1;}
}
static void fail(const char *s){fprintf(stderr,"BDJM51: %s\n",s);exit(1);}
static void sig(int n){(void)n;quit=1;}
static void checkquit(void){if(quit)exit(0);}
uint32_t DG_GetTicksMs(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))fail("clock_gettime");return (uint32_t)t.tv_sec*1000u+t.tv_nsec/1000000u;}
void DG_SleepMs(uint32_t ms){struct timespec t={ms/1000,(ms%1000)*1000000L};while(nanosleep(&t,&t)<0&&errno==EINTR){checkquit();}checkquit();}
static void receive_ack(void){char c=0;ssize_t n;do{checkquit();n=read(display_ack,&c,1);}while(n<0&&errno==EINTR);if(n!=1||c!='R')fail("DirectFB worker acknowledgement failed");}
static void start_display(void){
 int a[2],b[2];const char *path=getenv("BDJM51_DFB_WORKER");if(!path||!*path)path="./doom_dfb_worker";
 if(pipe2(a,O_CLOEXEC))fail("display frame pipe");if(pipe2(b,O_CLOEXEC)){close(a[0]);close(a[1]);fail("display ack pipe");}
 display_pid=fork();if(display_pid<0){close(a[0]);close(a[1]);close(b[0]);close(b[1]);fail("display fork");}
 if(display_pid==0){
  if(dup2(a[0],0)<0||dup2(b[1],3)<0)_exit(126);
  for(int i=0;i<2;i++){if(a[i]!=0&&a[i]!=3)close(a[i]);if(b[i]!=0&&b[i]!=3)close(b[i]);}
  fcntl(0,F_SETFD,0);fcntl(3,F_SETFD,0);
  execl(path,path,(char*)0);_exit(127);
 }
 close(a[0]);close(b[1]);display_in=a[1];display_ack=b[0];
 signal(SIGPIPE,SIG_IGN);receive_ack();
}
void DG_Init(void){
 if(sizeof(long)!=4||sizeof(pixel_t)!=4||DOOMGENERIC_RESX!=320||DOOMGENERIC_RESY!=200)fail("requires ARM32 320x200 RGB");
 atexit(cleanup);signal(SIGINT,sig);signal(SIGTERM,sig);signal(SIGHUP,sig);
 const char *limit=getenv("BDJM51_MAX_FRAMES");if(limit)maxframes=strtoul(limit,0,10);
 start_display();find_inputs();
 if(kb<0&&pad<0)fail("no Dell keyboard or BDJM51 virtual gamepad found");
 start=DG_GetTicksMs();fprintf(stderr,"BDJM51: DirectFB layer 1 and input ready; F12 exits; Start+Select exits\n");
}
void DG_DrawFrame(void){checkquit();size_t done=0;size_t bytes=320*200*sizeof(pixel_t);
 while(done<bytes){ssize_t n=write(display_in,(char*)DG_ScreenBuffer+done,bytes-done);if(n<0&&errno==EINTR){checkquit();continue;}if(n<=0)fail("DirectFB frame pipe write");done+=n;}
 receive_ack();frames++;if(frames%175==0)fprintf(stderr,"BDJM51 frames=%u elapsed_ms=%u\n",frames,DG_GetTicksMs()-start);if(maxframes&&frames>=maxframes){fprintf(stderr,"BDJM51 smoke limit reached: %u frames\n",frames);exit(0);}}
static unsigned char map(unsigned k){static const char nums[]="1234567890",row1[]="qwertyuiop",row2[]="asdfghjkl",row3[]="zxcvbnm";switch(k){case 1:return KEY_ESCAPE;case 14:return KEY_BACKSPACE;case 15:return KEY_TAB;case 28:return KEY_ENTER;case 29:case 97:return KEY_FIRE;case 42:case 54:return KEY_RSHIFT;case 56:case 100:return KEY_RALT;case 57:return KEY_USE;case 103:return KEY_UPARROW;case 108:return KEY_DOWNARROW;case 105:return KEY_LEFTARROW;case 106:return KEY_RIGHTARROW;case 17:return KEY_UPARROW;case 31:return KEY_DOWNARROW;case 30:return KEY_STRAFE_L;case 32:return KEY_STRAFE_R;case 18:return KEY_USE;case 12:return '-';case 13:return '=';case 87:return KEY_F11;case 119:return KEY_PAUSE;default:break;}if(k>=2&&k<=11)return nums[k-2];if(k>=16&&k<=25)return row1[k-16];if(k>=30&&k<=38)return row2[k-30];if(k>=44&&k<=50)return row3[k-44];if(k>=59&&k<=68)return KEY_F1+k-59;return 0;}

/* Linux input numeric codes deliberately kept separate from Doom key constants. */
static void push(unsigned char key,int down){
 if(!key)return;
 if(qwrite-qread>=1024)fail("input transition overflow");
 qkey[qwrite%1024]=key;qdown[qwrite%1024]=down;qwrite++;
}
static void change(unsigned char *slot,unsigned char key,int down){
 if(down){if(*slot||!key)return;*slot=key;if(refs[key]++==0)push(key,1);}
 else if(*slot){key=*slot;*slot=0;if(--refs[key]==0)push(key,0);}
}
static void release_device(int which){
 if(!which){for(int i=0;i<256;i++)change(&held[i],0,0);}
 else{for(int i=0;i<768;i++)change(&padheld[i],0,0);for(int i=0;i<6;i++)for(int j=0;j<2;j++)change(&axisheld[i][j],0,0);}
}
static void disconnect(int which){int *fd=which?&pad:&kb;release_device(which);if(*fd>=0){ioctl(*fd,0x40044590,0);close(*fd);*fd=-1;}dropping[which]=0;fprintf(stderr,"BDJM51: %s disconnected\n",which?"gamepad":"keyboard");}
static void find_inputs(void){
 char path[64],name[128];uint16_t id[4];
 for(int i=0;i<16&&(kb<0||pad<0);i++){
  snprintf(path,sizeof path,"/dev/input/event%d",i);int fd=open(path,O_RDONLY|O_NONBLOCK);if(fd<0)continue;
  if(!ioctl(fd,0x80084502,id)){
   if(kb<0&&id[0]==3&&id[1]==0x413c&&id[2]==0x2113){unsigned char keys[96]={0};if(ioctl(fd,0x80604521,keys)>=0&&(keys[28/8]&(1<<(28%8)))&&ioctl(fd,0x40044590,1)==0){kb=fd;fprintf(stderr,"BDJM51: Dell keyboard %s\n",path);continue;}}
   if(pad<0&&id[0]==6&&id[1]==0x2dc8&&id[2]==0x6001){memset(name,0,sizeof name);if(ioctl(fd,0x80804506,name)>=0&&!strncmp(name,"BDJM51 SN30 virtual gamepad",sizeof name)&&ioctl(fd,0x40044590,1)==0){pad=fd;fprintf(stderr,"BDJM51: SN30 gamepad %s\n",path);continue;}}
  }
  close(fd);
 }
}
static int inmenu(void){return menuactive||messageToPrint||gamestate==GS_DEMOSCREEN||demoplayback;}
static unsigned char padmap(unsigned code){int m=inmenu(),msg=messageToPrint;
 switch(code){
 case 304: /* BTN_A: physical A */ return msg?key_menu_confirm:m?key_menu_forward:key_use;
 case 305: /* BTN_B: physical B */ return msg?key_menu_abort:m?key_menu_back:key_fire;
 case 307: /* BTN_X */ if(m)return 0;if(!key_nextweapon)key_nextweapon=']';return key_nextweapon;
 case 308: /* BTN_Y */ return m?0:key_speed;
 case 310: return m?0:key_strafeleft;
 case 311: return m?0:key_straferight;
 case 312: return m?0:key_speed;
 case 313: return m?0:key_fire;
 case 314: return m?0:key_map_toggle;
 case 315: return key_menu_activate;
 case 167: return msg?key_menu_confirm:m?key_menu_forward:0; /* capture */
 default:return 0;
 }
}
static unsigned char axiskey(int a,int positive){int m=inmenu();
 switch(a){
 case 0: return positive?(m?key_menu_right:key_straferight):(m?key_menu_left:key_strafeleft);
 case 1: case 5: return positive?(m?key_menu_down:key_down):(m?key_menu_up:key_up);
 case 2: case 4: return positive?(m?key_menu_right:key_right):(m?key_menu_left:key_left);
 default:return 0;
 }
}
static void axis_event(unsigned code,int val){int a=-1;switch(code){case 0:a=0;break;case 1:a=1;break;case 3:a=2;break;case 4:a=3;break;case 16:a=4;break;case 17:a=5;break;default:return;}
 if(a==3)return; /* right vertical reserved */
 int v=a<4?val-2048:val;
 for(int j=0;j<2;j++){
  int x=j?v:-v;int active=a>=4?x>0:x>(axisheld[a][j]?500:850);
  change(&axisheld[a][j],active?axiskey(a,j):0,active);
 }
}
static unsigned char startheld,selectheld;
static void handle(int which,struct event *e){
 if(e->type==0&&e->code==3){release_device(which);dropping[which]=1;if(which)startheld=selectheld=0;return;}
 if(dropping[which]){if(e->type==0&&e->code==0)dropping[which]=0;return;}
 if(which&&e->type==3){axis_event(e->code,e->value);return;}
 if(e->type!=1||(e->value!=0&&e->value!=1))return;
 if(!which){if(e->code>=256)return;if(e->code==88&&e->value==1)exit(0);change(&held[e->code],map(e->code),e->value);return;}
 if(e->code>=768)return;
 if(e->code==315)startheld=e->value;if(e->code==314)selectheld=e->value;
 if(startheld&&selectheld)exit(0);
 change(&padheld[e->code],e->value?padmap(e->code):0,e->value);
}
int DG_GetKey(int *pressed,unsigned char *key){checkquit();
 if(qread==qwrite){qread=qwrite=0;
  uint32_t now=DG_GetTicksMs();if((kb<0||pad<0)&&now-lastscan>=1000){lastscan=now;find_inputs();}
  for(int i=0;i<128&&qread==qwrite;i++){
   struct pollfd p[2]={{kb,POLLIN,0},{pad,POLLIN,0}};int r=poll(p,2,0);
   if(r<0&&errno==EINTR)continue;if(r<=0)break;
   int which=turn; if(!p[which].revents)which^=1;turn=which^1;
   if(p[which].revents&(POLLERR|POLLHUP|POLLNVAL)){disconnect(which);if(which)startheld=selectheld=0;continue;}
   if(!(p[which].revents&POLLIN))break;
   struct event e;ssize_t n=read(p[which].fd,&e,sizeof e);
   if(n<0&&(errno==EINTR||errno==EAGAIN))continue;
   if(n!=sizeof e){disconnect(which);if(which)startheld=selectheld=0;continue;}
   handle(which,&e);
  }
 }
 if(qread==qwrite)return 0;*pressed=qdown[qread%1024];*key=qkey[qread%1024];qread++;return 1;
}
void DG_SetWindowTitle(const char *s){fprintf(stderr,"BDJM51: %s\n",s);}
int main(int argc,char **argv){doomgeneric_Create(argc,argv);for(;;){checkquit();doomgeneric_Tick();}}
