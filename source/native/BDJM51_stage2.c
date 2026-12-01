/* BD-JM51 stage-two direct-exec diagnostics. Linux ARM EABI32, no libc. */
#define S_exit 1
#define S_read 3
#define S_write 4
#define S_open 5
#define S_close 6
#define S_execve 11
#define S_getuid 24
#define S_geteuid 49
#define S_dup2 63
#define S_readlink 85
#define O_RDONLY 0
#define O_WRONLY 1
#define O_CREAT 64
#define O_TRUNC 512
static inline long syscall3(long nr,long a,long b,long c){
 register long r0 __asm__("r0")=a;
 register long r1 __asm__("r1")=b;
 register long r2 __asm__("r2")=c;
 register long r7 __asm__("r7")=nr;
 __asm__ volatile("svc #0":"+r"(r0):"r"(r1),"r"(r2),"r"(r7):"memory","cc");
 return r0;
}
static int logfd=-1;
static unsigned long sl(const char*s){unsigned long n=0;while(s[n])n++;return n;}
static void out(const char*s){if(logfd>=0)syscall3(S_write,logfd,(long)s,sl(s));}
static void num(long v){char b[32];int i=30;unsigned long x;if(v<0){out("-");x=(unsigned long)(-v);}else x=(unsigned long)v;b[31]=0;do{b[i--]=(char)('0'+x%10);x/=10;}while(x&&i>=0);out(b+i+1);}
static int cp(char*dst,int pos,const char*s,int cap){int j=0;while(s[j]){if(pos+j>=cap-1)return -1;dst[pos+j]=s[j];j++;}dst[pos+j]=0;return 0;}
static void filepeek(const char*name){char buf[512];long fd=syscall3(S_open,(long)name,O_RDONLY,0);out("file ");out(name);out(" open=");num(fd);out("\n");if(fd<0)return;long n=syscall3(S_read,fd,(long)buf,sizeof(buf));out("read=");num(n);out("\n");if(n>0){out("----\n");syscall3(S_write,logfd,(long)buf,n);out("\n----\n");}syscall3(S_close,fd,0,0);}
static void quit(int n){syscall3(S_exit,n,0,0);while(1){}}
void _start(void){
 char path[512],script[512],logpath[512];
 const char*exe="/proc/self/exe";
 long n=syscall3(S_readlink,(long)exe,(long)path,sizeof(path)-1);
 if(n<=0||n>470)quit(1);
 path[n]=0;int pos=(int)n;while(pos>0&&path[pos-1]!='/')pos--;if(!pos)quit(2);
 for(int i=0;i<=pos;i++){script[i]=path[i];logpath[i]=path[i];}
 if(cp(script,pos,"BDJM51_TEST.SH",sizeof(script))<0)quit(3);
 if(cp(logpath,pos,"BDJM51_STAGE2_LOG.TXT",sizeof(logpath))<0)quit(4);
 logfd=syscall3(S_open,(long)logpath,O_WRONLY|O_CREAT|O_TRUNC,0644);
 if(logfd<0)quit(5);
 out("BD-JM51 STAGE2: native code running; this log is independent of the shell.\n");
 out("self=/proc/self/exe -> ");out(path);out("\n");
 out("uid=");num(syscall3(S_getuid,0,0,0));out(" euid=");num(syscall3(S_geteuid,0,0,0));out("\n");
 filepeek("/proc/self/status");
 filepeek("/proc/mounts");
 {long x=syscall3(S_open,(long)"/bin/sh",O_RDONLY,0);out("/bin/sh open=");num(x);out("\n");if(x>=0)syscall3(S_close,x,0,0);}
 {long x=syscall3(S_open,(long)script,O_RDONLY,0);out("script open=");num(x);out("\n");if(x>=0)syscall3(S_close,x,0,0);}
 out("shell script path: ");out(script);out("\n");
 out("Opening shell capture file...\n");
 char shelllog[512];for(int i=0;i<=pos;i++)shelllog[i]=path[i];
 if(cp(shelllog,pos,"BDJM51_STAGE2_SHELL.TXT",sizeof(shelllog))<0)quit(6);
 long fd=syscall3(S_open,(long)shelllog,O_WRONLY|O_CREAT|O_TRUNC,0644);
 out("shell log open fd=");num(fd);out("\n");
 if(fd<0){out("FAILED shell log open\n");quit(7);}
 out("Now attempting direct execve(/bin/sh, BDJM51_TEST.SH), without fork.\n");
 /* Redirect child's fd 1 & 2 but leave independent diagnostic log open. */
 long d1=syscall3(S_dup2,fd,1,0);long d2=syscall3(S_dup2,fd,2,0);
 out("dup2(stdout)=");num(d1);out(" dup2(stderr)=");num(d2);out("\n");
 syscall3(S_close,fd,0,0);
 char*argv[]={"/bin/sh",script,0};
 char*env[]={"PATH=/usr/sbin:/usr/bin:/sbin:/bin",0};
 long ret=syscall3(S_execve,(long)argv[0],(long)argv,(long)env);
 out("execve(/bin/sh) returned failure ");num(ret);out(" (negative Linux errno).\n");
 quit(9);
}
