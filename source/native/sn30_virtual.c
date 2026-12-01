#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <linux/usbdevice_fs.h>
#include <linux/input.h>
#include <linux/uinput.h>
static volatile sig_atomic_t stop;
static void sig(int n){(void)n;stop=1;}
static int transfer(int fd,unsigned ep,unsigned char *b,int len,int ms){struct usbdevfs_bulktransfer t={ep,len,ms,b};return ioctl(fd,USBDEVFS_BULK,&t);}
static void dump(unsigned char *b,int n){int i;printf("%d bytes:",n);for(i=0;i<n;i++)printf(" %02x",b[i]);puts("");}
static int ui=-1,created=0;
static const unsigned short keys[]={BTN_Y,BTN_X,BTN_B,BTN_A,0,0,BTN_TR,BTN_TR2,BTN_SELECT,BTN_START,BTN_THUMBR,BTN_THUMBL,BTN_MODE,KEY_RECORD,0,0,0,0,0,0,0,0,BTN_TL,BTN_TL2};
static const char *names[]={"Y","X","B","A", "SR","SL","R","ZR","Select","Start","R3","L3","Home","Capture","reserved","reserved","Down","Up","Right","Left","SR-left","SL-left","L","ZL"};
static const int axes[]={ABS_X,ABS_Y,ABS_RX,ABS_RY,ABS_HAT0X,ABS_HAT0Y};
static int emit(int type,int code,int val){struct input_event e; memset(&e,0,sizeof e);e.type=type;e.code=code;e.value=val;return write(ui,&e,sizeof e)==sizeof e?0:-1;}
static int setup(void){struct uinput_user_dev d;int i;ui=open("/dev/input/uinput",O_WRONLY);if(ui<0)return -1;memset(&d,0,sizeof d);strcpy(d.name,"BDJM51 SN30 virtual gamepad");d.id.bustype=BUS_VIRTUAL;d.id.vendor=0x2dc8;d.id.product=0x6001;d.id.version=1;
if(ioctl(ui,UI_SET_EVBIT,EV_KEY)<0||ioctl(ui,UI_SET_EVBIT,EV_ABS)<0)return -1;
for(i=0;i<24;i++)if(keys[i]&&ioctl(ui,UI_SET_KEYBIT,keys[i])<0)return -1;
for(i=0;i<6;i++){int a=axes[i];if(ioctl(ui,UI_SET_ABSBIT,a)<0)return -1;d.absmin[a]=i<4?0:-1;d.absmax[a]=i<4?4095:1;d.absflat[a]=i<4?200:0;}
if(write(ui,&d,sizeof d)!=sizeof d||ioctl(ui,UI_DEV_CREATE)<0)return -1;created=1;return 0;}
static int report(const unsigned char *b,int n){static unsigned old=0;static int prev[6]={-999,-999,-999,-999,-999,-999},shown[4]={-999,-999,-999,-999};unsigned bits;int a[6],i,changed=0;if(n<12||b[0]!=0x30)return 0;bits=b[3]|(b[4]<<8)|(b[5]<<16);a[0]=b[6]|((b[7]&15)<<8);a[1]=4095-((b[7]>>4)|(b[8]<<4));a[2]=b[9]|((b[10]&15)<<8);a[3]=4095-((b[10]>>4)|(b[11]<<4));a[4]=!!(bits&(1u<<18))-!!(bits&(1u<<19));a[5]=!!(bits&(1u<<16))-!!(bits&(1u<<17));
for(i=0;i<24;i++)if((bits^old)&(1u<<i)){int v=!!(bits&(1u<<i));printf("byte %d mask %02x %s %s\n",3+i/8,1<<(i%8),names[i],v?"DOWN":"UP");if(keys[i]){if(emit(EV_KEY,keys[i],v)<0)return -1;changed=1;}}old=bits;
for(i=0;i<6;i++)if(a[i]!=prev[i]){if(emit(EV_ABS,axes[i],a[i])<0)return -1;prev[i]=a[i];changed=1;if(i<4&&(abs(a[i]-shown[i])>=350|| (abs(a[i]-2048)<100&&abs(shown[i]-2048)>=100))){printf("axis %d = %d\n",axes[i],a[i]);shown[i]=a[i];}}
return changed?emit(EV_SYN,SYN_REPORT,0):0;}
static void cleanup_ui(void){int i;if(created){for(i=0;i<24;i++)if(keys[i])emit(EV_KEY,keys[i],0);for(i=0;i<6;i++)emit(EV_ABS,axes[i],i<4?2048:0);emit(EV_SYN,SYN_REPORT,0);ioctl(ui,UI_DEV_DESTROY);}if(ui>=0)close(ui);}
int main(int argc,char **argv){int fd,n,i,iface=0,claimed=0,detached=0,rc=1,init=1,in=0,out=0,alt=-1; unsigned char b[4096];struct stat st;struct usbdevfs_getdriver gd={0,{0}};struct usbdevfs_ioctl op={0,USBDEVFS_DISCONNECT,NULL};setvbuf(stdout,NULL,_IOLBF,0);signal(SIGINT,sig);signal(SIGTERM,sig);
if(argc!=1){puts("usage: sn30_virtual");return 1;}
fd=open("/tmp/sn30_usb",O_RDWR);if(fd<0){perror("open");return 1;}if(fstat(fd,&st)||!S_ISCHR(st.st_mode)||major(st.st_rdev)!=189){puts("Not USB major 189");goto end;}
n=read(fd,b,sizeof b);if(n<18){perror("descriptor read");goto end;}dump(b,18);if(b[8]!=0x7e||b[9]!=5||b[10]!=9||b[11]!=0x20){puts("Not Switch mode 057e:2009; refusing");goto end;}
for(i=18;i+2<=n&&b[i]>=2&&i+b[i]<=n;i+=b[i]){if(b[i+1]==4&&b[i]>=9)alt=(b[i+2]==0&&b[i+3]==0&&b[i+5]==3)?0:-1;if(alt==0&&b[i+1]==5&&b[i]>=7&&(b[i+3]&3)==3){if(b[i+2]&128)in=b[i+2];else out=b[i+2];}}
printf("Interrupt endpoints IN=%02x OUT=%02x\n",in,out);if(ioctl(fd,USBDEVFS_GETDRIVER,&gd)==0)printf("Interface 0 driver: %s\n",gd.driver);else perror("GETDRIVER");if(!init){rc=0;goto end;}if(!in||!out){puts("Missing endpoints; refusing");goto end;}
if(strcmp(gd.driver,"usbhid")){puts("Expected usbhid; refusing detach");goto end;}if(ioctl(fd,USBDEVFS_IOCTL,&op)<0){perror("DISCONNECT");goto end;}detached=1;if(ioctl(fd,USBDEVFS_CLAIMINTERFACE,&iface)<0){perror("CLAIMINTERFACE");goto end;}claimed=1;puts("Claimed controller interface 0 only");
{unsigned char cmds[]={1,2,3,2,4};for(i=0;i<5&&!stop;i++){unsigned char p[2]={0x80,cmds[i]};printf("OUT %02x %02x\n",p[0],p[1]);n=transfer(fd,out,p,2,1000);if(n!=2){if(n<0)perror("OUT");else printf("short OUT %d\n",n);goto end;}if(cmds[i]!=4){n=transfer(fd,in,b,64,800);if(n<0)perror("IN reply");else dump(b,n);}}}
if(!stop){unsigned char p[12]={1,0,0,1,0x40,0x40,0,1,0x40,0x40,3,0x30};puts("Request full input reports: subcommand 03 30");n=transfer(fd,out,p,sizeof p,1000);if(n<0)perror("report mode OUT");else printf("OUT %d bytes\n",n);}
if(stop)goto end;if(setup()<0){perror("uinput setup");goto end;}puts("Virtual device created; move controls, Ctrl-C stops. Labels provisional.");{int misses=0;while(!stop){n=transfer(fd,in,b,64,200);if(n<0){if(errno==EINTR)continue;if(errno==ETIMEDOUT&&++misses<5)continue;perror("IN");goto end;}if(n>=12&&b[0]==0x30){misses=0;if(report(b,n)<0){perror("uinput write");goto end;}}else if(++misses>=50){puts("No gamepad reports");goto end;}}}rc=0;
end:cleanup_ui();if(claimed&&ioctl(fd,USBDEVFS_RELEASEINTERFACE,&iface)<0)perror("RELEASE");if(detached){op.ioctl_code=USBDEVFS_CONNECT;if(ioctl(fd,USBDEVFS_IOCTL,&op)<0)perror("CONNECT (unplug/replug controller)");else puts("Driver reattached");}close(fd);return rc;}
