/* BD-JM51 native RPC test; only Home and decimal digits. */
extern int IMtkCfg_Init(void), IMtkCfg_Terminate(void);
extern int IMtkCfg_Sys_SendIRKey(unsigned,unsigned,unsigned);
extern int printf(const char*,...), fflush(void*), usleep(unsigned);
int main(int argc,char **argv){
 if(argc!=2 || !argv[1][0]) return 2;
 unsigned n=0; for(char *p=argv[1];*p;p++){if((*p<'0'||*p>'9')&&*p!='H')return 2;if(++n>8)return 2;}
 int r=IMtkCfg_Init(); printf("cfg init=%d\n",r);fflush(0);if(r)return 1;
 for(char *p=argv[1];*p;p++){
 unsigned k=*p=='H'?0x8f001u:0x10030u+(unsigned)(*p-'0');
 printf("send %c key=0x%08x\n",*p,k);fflush(0);
 r=IMtkCfg_Sys_SendIRKey(0,k,50);printf("result=%d\n",r);fflush(0);if(r)break;usleep(500000);
 }
 int t=IMtkCfg_Terminate();printf("terminate=%d\n",t);fflush(0);return r||t?1:0;
}
