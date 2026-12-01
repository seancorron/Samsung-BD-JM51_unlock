/* BD-JM51 native DirectFB worker. ARM glibc; uses verified Samsung ABI. */
extern int DirectFBInit(int *,char ***);
extern int DirectFBCreate(void **);
extern const char *DirectFBErrorString(int);
extern int printf(const char *,...);
extern int fflush(void *);
extern int read(int,void *,unsigned);
extern int write(int,const void *,unsigned);
#define M(o,off,type) ((type)(*(void **)((char *)(o)+(off))))
typedef int (*release_t)(void *);
typedef int (*layer_t)(void *,unsigned,void **);
typedef int (*level_t)(void *,int);
typedef int (*surface_t)(void *,void **);
typedef int (*size_tfn)(void *,int *,int *);
typedef int (*lock_t)(void *,unsigned,void **,int *);
typedef int (*format_t)(void *,unsigned *);
typedef int (*flip_t)(void *,void *,unsigned);
static unsigned pixels[320*200], xs[960], ys[720];
static int report(const char *name,int r){printf("DFB worker: %s -> %d (%s)\n",name,r,r?DirectFBErrorString(r):"OK");fflush(0);return r;}
static int getframe(void){unsigned n=0;while(n<sizeof pixels){int k=read(0,(char*)pixels+n,sizeof pixels-n);if(k<=0)return n||k<0?-1:0;n+=k;}return 1;}
static int ack(void){char c='R';return write(3,&c,1)==1?0:1;}
int main(int argc,char **argv){
 void *dfb=0,*layer=0,*surf=0;int r=0,w=0,h=0,exclusive=0;unsigned fmt=0,frames=0;
 if((r=report("DirectFBInit",DirectFBInit(&argc,&argv))))goto out;
 if((r=report("DirectFBCreate",DirectFBCreate(&dfb))))goto out;
 if(!dfb){r=99;goto out;}
 if((r=report("GetDisplayLayer",M(dfb,0x34,layer_t)(dfb,1,&layer))))goto out;
 if(!layer){r=99;goto out;}
 if((r=report("SetCooperativeLevel(EXCLUSIVE)",M(layer,0x28,level_t)(layer,1))))goto out;
 exclusive=1;
 if((r=report("GetSurface",M(layer,0x20,surface_t)(layer,&surf))))goto out;
 if(!surf){r=99;goto out;}
 if((r=report("GetSize",M(surf,0x18,size_tfn)(surf,&w,&h))))goto out;
 if((r=report("GetPixelFormat",M(surf,0x20,format_t)(surf,&fmt))))goto out;
 printf("DFB worker: %dx%d format=0x%08x\n",w,h,fmt);fflush(0);
 if(w!=1280||h!=720||fmt!=0x00418c04){r=98;goto out;}
 for(unsigned x=0;x<960;x++)xs[x]=x*320/960;
 for(unsigned y=0;y<720;y++)ys[y]=y*200/720;
 if((r=ack()))goto out;
 for(;;){int k=getframe();if(k<=0){r=k<0?96:0;break;}
  void *ptr=0;int pitch=0;
  if((r=M(surf,0x34,lock_t)(surf,2,&ptr,&pitch))){report("Lock",r);break;}
  if(!ptr||pitch<5120||pitch>32768||(pitch&3)){M(surf,0x3c,release_t)(surf);r=97;break;}
  for(unsigned y=0;y<720;y++){
   unsigned *row=(unsigned*)((char*)ptr+y*pitch);
   const unsigned *src=pixels+ys[y]*320;
   for(unsigned x=0;x<160;x++)row[x]=0xff000000u;
   for(unsigned x=0;x<960;x++)row[x+160]=0xff000000u|(src[xs[x]]&0xffffffu);
   for(unsigned x=1120;x<1280;x++)row[x]=0xff000000u;
  }
  if((r=M(surf,0x3c,release_t)(surf))){report("Unlock",r);break;}
  if((r=M(surf,0x40,flip_t)(surf,0,0))){report("Flip",r);break;}
  if(++frames==1||frames%175==0){printf("DFB worker: frames=%u pitch=%d\n",frames,pitch);fflush(0);}
  if((r=ack()))break;
 }
 out:
 if(surf)report("Release surface",M(surf,0x0c,release_t)(surf));
 if(layer&&exclusive)report("Restore SHARED",M(layer,0x28,level_t)(layer,0));
 if(layer)report("Release layer",M(layer,0x0c,release_t)(layer));
 if(dfb)report("Release DirectFB",M(dfb,0x0c,release_t)(dfb));
 printf("DFB worker: exit status=%d frames=%u\n",r,frames);fflush(0);return r?1:0;
}
