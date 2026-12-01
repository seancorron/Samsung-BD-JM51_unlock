/* BD-JM51 dynamic USB script launcher. ARM EABI Linux 3.x, statically linked,
 * freestanding Linux syscalls, no libc. Never writes to USB or firmware.
 * AutoScript CLI_exec can reference the stable internal installation path.
 */
#define SYS_EXIT 1
#define SYS_FORK 2
#define SYS_READ 3
#define SYS_WRITE 4
#define SYS_OPEN 5
#define SYS_CLOSE 6
#define SYS_WAIT4 114
#define SYS_EXECVE 11
#define O_RDONLY 0
#define O_WRONLY 1
#define O_CREAT 64
#define O_APPEND 1024
static inline long sc3(long nr,long a,long b,long c){
 register long r0 __asm__("r0")=a;
 register long r1 __asm__("r1")=b;
 register long r2 __asm__("r2")=c;
 register long r7 __asm__("r7")=nr;
 __asm__ volatile("svc #0":"+r"(r0):"r"(r1),"r"(r2),"r"(r7):"memory","cc");
 return r0;
}
static int len(const char*s){int n=0;while(s[n])n++;return n;}
static void logit(const char*s){
 long fd=sc3(SYS_OPEN,(long)"/tmp/BDJM51_LAUNCHER.LOG",O_WRONLY|O_CREAT|O_APPEND,0644);
 if(fd>=0){sc3(SYS_WRITE,fd,(long)s,len(s));sc3(SYS_CLOSE,fd,0,0);}
}
static void exitnow(int n){sc3(SYS_EXIT,n,0,0);for(;;);}
static int eq(const char*a,const char*b){while(*a&&*b&&*a==*b){a++;b++;}return *a==*b;}
static int copy(char*dst,int cap,const char*src){int i=0;while(src[i]&&i<cap-1){dst[i]=src[i];i++;}dst[i]=0;return !src[i];}
static int exists(const char*p){long fd=sc3(SYS_OPEN,(long)p,O_RDONLY,0);if(fd<0)return 0;sc3(SYS_CLOSE,fd,0,0);return 1;}
static int check_mount(char *dir,int cap){
 char path[512]; int n=0;
 while(dir[n]&&n<cap-1&&n<450){path[n]=dir[n];n++;}
 if(n==0||n>=cap-1||n>=450)return 0;
 if(path[n-1]!='/')path[n++]='/';
 const char *fname="BDJM51_TEST.SH";int j=0;
 while(fname[j]&&n<510)path[n++]=fname[j++];path[n]=0;
 if(fname[j])return 0;
 return exists(path);
}
static int parse_mounts(char *out,int cap){
 long fd=sc3(SYS_OPEN,(long)"/proc/mounts",O_RDONLY,0);
 if(fd<0)return 0;
 char buf[8192];long got=sc3(SYS_READ,fd,(long)buf,sizeof(buf)-1);
 sc3(SYS_CLOSE,fd,0,0);if(got<=0)return 0;buf[got]=0;
 long pos=0;
 while(pos<got){
  char dev[160],mount[480];int a=0,b=0;
  while(pos<got&&buf[pos]==' ')pos++;
  while(pos<got&&buf[pos]!=' '&&buf[pos]!='\n') {if(a<159)dev[a++]=buf[pos];pos++;}dev[a]=0;
  while(pos<got&&buf[pos]==' ')pos++;
  while(pos<got&&buf[pos]!=' '&&buf[pos]!='\n') {if(b<479)mount[b++]=buf[pos];pos++;}mount[b]=0;
  while(pos<got&&buf[pos]!='\n')pos++;if(pos<got)pos++;
  /* Only mountpoints backed by USB-like block devices, not arbitrary dirs. */
  if(dev[0]=='/'&&dev[1]=='d'&&dev[2]=='e'&&dev[3]=='v'&&dev[4]=='/'&&dev[5]=='s'&&dev[6]=='d'&&b>0&&check_mount(mount,sizeof(mount))){
    if(copy(out,cap,mount))return 1;
  }
 }
 return 0;
}
void _start(void){
 logit("Launcher invoked.\n");
 char mount[480];
 if(!parse_mounts(mount,sizeof(mount))){
  /* Manual read-only mount fallback is useful for diagnostics over Telnet. */
  if(check_mount("/tmp/usbtest",480))copy(mount,sizeof(mount),"/tmp/usbtest");
  else {logit("No mounted USB with BDJM51_TEST.SH; did not launch script.\n");exitnow(2);}
 }
 logit("Found diagnostic script; invoking /bin/sh.\n");
 char path[512];int n=0;
 while(mount[n]&&n<450){path[n]=mount[n];n++;}
 if(n==0)exitnow(3);
 if(path[n-1]!='/')path[n++]='/';
 const char *s="BDJM51_TEST.SH";int j=0;while(s[j]&&n<511)path[n++]=s[j++];path[n]=0;
 if(s[j])exitnow(4);
 long pid=sc3(SYS_FORK,0,0,0);
 if(pid<0){logit("fork failed.\n");exitnow(5);}
 if(pid==0){
  char *args[]={(char*)"/bin/sh",path,0};
  char *env[]={(char*)"PATH=/usr/sbin:/usr/bin:/sbin:/bin",0};
  sc3(SYS_EXECVE,(long)"/bin/sh",(long)args,(long)env);
  logit("execve /bin/sh failed.\n");exitnow(6);
 }
 logit("Script child spawned.\n");
 exitnow(0);
}
