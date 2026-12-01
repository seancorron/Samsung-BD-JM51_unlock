#include "bd_legacy.inc"
extern void bd_opl_sample(int16_t *s);
static int use_opl, opl_gain=2, opl_ready;
static boolean new_init(void){const char *m=getenv("BDJM51_MUSIC_SYNTH");if(!active)return false;if(m&&!strcmp(m,"legacy"))return legacy_module.Init();pthread_mutex_lock(&lock);use_opl=music_opl_module.Init();opl_ready=use_opl;pthread_mutex_unlock(&lock);if(!use_opl)return legacy_module.Init();const char *g=getenv("BDJM51_MUSIC_GAIN");opl_gain=g?parse_music_gain(g):2;fprintf(stderr,"BD music: synth=Chocolate Doom / Nuked OPL3-fast, gain=%dx\n",opl_gain);return true;}
static void music_mix(int *l,int *r){if(!use_opl){legacy_mix(l,r);return;}if(!opl_ready)return;int16_t s[2];bd_opl_sample(s);*l=add_music_sample(*l,s[0]*opl_gain);*r=add_music_sample(*r,s[1]*opl_gain);}
#define WRAP0(name,member) static void name(void){if(!use_opl){legacy_module.member();return;}pthread_mutex_lock(&lock);music_opl_module.member();pthread_mutex_unlock(&lock);}
WRAP0(new_stop,StopSong) WRAP0(new_pause,PauseMusic) WRAP0(new_resume,ResumeMusic)
static void new_shutdown(void){if(!use_opl){legacy_module.Shutdown();return;}pthread_mutex_lock(&lock);opl_ready=0;music_opl_module.Shutdown();pthread_mutex_unlock(&lock);}
static void new_volume(int n){if(!use_opl){legacy_module.SetMusicVolume(n);return;}pthread_mutex_lock(&lock);music_opl_module.SetMusicVolume(n);pthread_mutex_unlock(&lock);}
static void *new_register(void *d,int n){if(!use_opl)return legacy_module.RegisterSong(d,n);pthread_mutex_lock(&lock);void *p=music_opl_module.RegisterSong(d,n);pthread_mutex_unlock(&lock);return p;}
static void new_unregister(void *p){if(!use_opl){legacy_module.UnRegisterSong(p);return;}pthread_mutex_lock(&lock);music_opl_module.UnRegisterSong(p);pthread_mutex_unlock(&lock);}
static void new_play(void *p,boolean loop){if(!use_opl){legacy_module.PlaySong(p,loop);return;}pthread_mutex_lock(&lock);music_opl_module.PlaySong(p,loop);pthread_mutex_unlock(&lock);}
static boolean new_playing(void){if(!use_opl)return legacy_module.MusicIsPlaying();pthread_mutex_lock(&lock);boolean r=music_opl_module.MusicIsPlaying();pthread_mutex_unlock(&lock);return r;}
music_module_t bd_music_module={mdevices,sizeof mdevices/sizeof mdevices[0],new_init,new_shutdown,new_volume,new_pause,new_resume,new_register,new_unregister,new_play,new_stop,new_playing,music_poll};
