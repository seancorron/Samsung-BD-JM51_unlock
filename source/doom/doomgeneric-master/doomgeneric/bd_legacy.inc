/* Lightweight MUS wavetable synthesizer, GPL-2.0-or-later.
 * Included in i_bdjm51sound.c; all playback state protected by lock. */
#include <math.h>
#define MV 32
struct song {unsigned len; unsigned char data[];};
struct mch {int patch,vol,pan,expr,vel,bend,sustain;};
struct mv {unsigned phase,step; int on,ch,note,vel,env,release,held,wave;};
static struct mch mc[16]; static struct mv mv[MV];
static struct song *song; static unsigned pos,delay,rem,noise=1234567;
static int looping,paused,mvol=100,mtables;
/* Integer gain, read once before playback. Invalid values use the default. */
static int music_gain=4;
static int parse_music_gain(const char *s)
{
    if (!s || s[0] < '1' || s[0] > '8' || s[1]) return 4;
    return s[0]-'0';
}
/* Limit music to the remaining PCM headroom without attenuating SFX.
 * Existing final PCM clamp still handles SFX-only overloads. */
static int add_music_sample(int sfx,int sample)
{
    if (sample > 0) {
        int room=32767-sfx;
        if (room<0) room=0;
        if (sample>room) sample=room;
    } else if (sample < 0) {
        int room=-32768-sfx;
        if (room>0) room=0;
        if (sample<room) sample=room;
    }
    return sfx+sample;
}

static short waves[5][256]; static unsigned steps[128][256];
static void mt_init(void){if(mtables)return;for(int i=0;i<256;i++){double a=6.283185307179586*i/256.;waves[0][i]=sin(a)*1024;waves[1][i]=(sin(a)+.42*sin(2*a)+.2*sin(3*a))*650;waves[2][i]=(sin(a)+.33*sin(3*a)+.2*sin(5*a))*650;waves[3][i]=(sin(a)+.5*sin(2*a)+.33*sin(3*a)+.25*sin(4*a))*500;waves[4][i]=(sin(a)+.55*sin(3*a)+.35*sin(7*a))*500;}double bend[256];for(int b=0;b<256;b++)bend[b]=pow(2.,(b-128)/768.);for(int n=0;n<128;n++){double base=440.*pow(2.,(n-69)/12.)*4294967296./48000.;for(int b=0;b<256;b++)steps[n][b]=(unsigned)(base*bend[b]);}mtables=1;}
static void reset_song(void){pos=delay=rem=0;memset(mv,0,sizeof mv);for(int c=0;c<16;c++)mc[c]=(struct mch){0,100,64,127,64,128,0};}
static void release_ch(int c,int immediate){for(int j=0;j<MV;j++)if(mv[j].on&&mv[j].ch==c){if(immediate)mv[j].on=0;else mv[j].release=1;}}
static void note_on(int c,int n,int vel){if(!vel)return;int j=0;for(int k=0;k<MV;k++){if(!mv[k].on){j=k;break;}if(mv[k].env<mv[j].env)j=k;}int patch=mc[c].patch;int wave=patch<8?1:patch<16?0:patch<24?2:patch<40?3:patch<56?2:patch<80?4:1;mv[j]=(struct mv){0,steps[n][mc[c].bend],1,c,n,vel,0,0,0,wave};}
static int getm(void){return song&&pos<song->len?song->data[pos++]:-1;}
static void events(void){for(int guard=0; song&&!delay&&guard<2048;guard++){int e=getm();if(e<0)goto bad;int c=e&15,t=(e>>4)&7,a,b;switch(t){case 0:a=getm();if(a<0)goto bad;for(int j=0;j<MV;j++)if(mv[j].on&&mv[j].ch==c&&mv[j].note==(a&127)){if(mc[c].sustain)mv[j].held=1;else mv[j].release=1;}break;case 1:a=getm();if(a<0)goto bad;if(a&128){b=getm();if(b<0)goto bad;mc[c].vel=b&127;}note_on(c,a&127,mc[c].vel);break;case 2:a=getm();if(a<0)goto bad;mc[c].bend=a;for(int j=0;j<MV;j++)if(mv[j].on&&mv[j].ch==c)mv[j].step=steps[mv[j].note][a];break;case 3:a=getm();if(a<0)goto bad;if(a==10||a==11)release_ch(c,a==10);if(a==14){mc[c].vol=100;mc[c].pan=64;mc[c].expr=127;mc[c].sustain=0;for(int j=0;j<MV;j++)if(mv[j].ch==c&&mv[j].held)mv[j].release=1;}break;case 4:a=getm();b=getm();if(a<0||b<0)goto bad;b&=127;if(a==0)mc[c].patch=b;else if(a==3)mc[c].vol=b;else if(a==4)mc[c].pan=b;else if(a==5)mc[c].expr=b;else if(a==8){mc[c].sustain=b>=64;if(!mc[c].sustain)for(int j=0;j<MV;j++)if(mv[j].ch==c&&mv[j].held)mv[j].release=1;}break;case 6:if(looping){reset_song();continue;}goto bad;default:goto bad;}if(e&128){unsigned ticks=0;int k=0;do{a=getm();if(a<0||++k>4||ticks>1000000)goto bad;ticks=ticks*128+(a&127);}while(a&128);uint64_t frames=(uint64_t)ticks*48000+rem;delay=frames/140;rem=frames%140;}}if(song&&!delay)goto bad;return;bad:song=NULL;memset(mv,0,sizeof mv);}
static void legacy_mix(int *l,int *r){if(!song||paused)return;if(!delay)events();if(!song)return;if(delay)delay--;int ml=0,mr=0;for(int j=0;j<MV;j++){struct mv *a=&mv[j];if(!a->on)continue;struct mch *c=&mc[a->ch];if(a->ch==15){if(a->env==0&&!a->release){a->env=1024;a->release=1;}else a->env-=1+(a->note>=42?2:0);}else if(a->release)a->env-=2;else if(a->env<1024)a->env+=8;if(a->env<=0){a->on=0;continue;}int x=waves[a->wave][a->phase>>24];if(a->ch==15){noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;x=(a->note<41)?(x+((int)(noise&1023)-512))/2:(int)(noise&2047)-1024;}a->phase+=a->step;int amp=(a->vel*c->vol*c->expr)>>14;int y=((x*a->env)>>10)*amp/128;ml+=y*(127-c->pan)/64;mr+=y*c->pan/64;}*l=add_music_sample(*l,ml*mvol*music_gain/127);*r=add_music_sample(*r,mr*mvol*music_gain/127);}
static boolean music_init(void){music_gain=parse_music_gain(getenv("BDJM51_MUSIC_GAIN"));fprintf(stderr,"BD music: gain=%dx (BDJM51_MUSIC_GAIN)\n",music_gain);mt_init();return active;}
static void music_stop(void){pthread_mutex_lock(&lock);song=NULL;memset(mv,0,sizeof mv);pthread_mutex_unlock(&lock);}
static void music_shutdown(void){music_stop();}
static void music_volume(int n){pthread_mutex_lock(&lock);mvol=n<0?0:n>127?127:n;pthread_mutex_unlock(&lock);}
static void music_pause(void){pthread_mutex_lock(&lock);paused=1;pthread_mutex_unlock(&lock);}
static void music_resume(void){pthread_mutex_lock(&lock);paused=0;pthread_mutex_unlock(&lock);}
static void *music_register(void *data,int len){unsigned char *p=data;if(len<16||memcmp(p,"MUS\x1a",4)){fprintf(stderr,"BD music: unsupported song format (MUS required)\n");return NULL;}unsigned n=p[4]|p[5]<<8,off=p[6]|p[7]<<8;if(off<16||off>(unsigned)len||!n||n>(unsigned)len-off)return NULL;struct song *s=malloc(sizeof *s+n);if(s){s->len=n;memcpy(s->data,p+off,n);}return s;}
static void music_unregister(void *h){pthread_mutex_lock(&lock);if(song==h){song=NULL;memset(mv,0,sizeof mv);}pthread_mutex_unlock(&lock);free(h);}
static void music_play(void *h,boolean loop){pthread_mutex_lock(&lock);song=h;looping=loop;paused=0;reset_song();pthread_mutex_unlock(&lock);if(h)fprintf(stderr,"BD music: MUS playback started, loop=%d\n",loop);}
static boolean music_playing(void){pthread_mutex_lock(&lock);int p=song!=NULL;pthread_mutex_unlock(&lock);return p;}
static void music_poll(void){}
static snddevice_t mdevices[]={SNDDEVICE_SB,SNDDEVICE_ADLIB,SNDDEVICE_GENMIDI,SNDDEVICE_GUS,SNDDEVICE_WAVEBLASTER,SNDDEVICE_SOUNDCANVAS,SNDDEVICE_AWE32};
music_module_t legacy_module={mdevices,sizeof mdevices/sizeof mdevices[0],music_init,music_shutdown,music_volume,music_pause,music_resume,music_register,music_unregister,music_play,music_stop,music_playing,music_poll};
