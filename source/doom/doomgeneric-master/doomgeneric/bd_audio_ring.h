/* Shared ABI: 32-bit words, stereo signed little-endian PCM. */
#ifndef BD_AUDIO_RING_H
#define BD_AUDIO_RING_H
#define BD_FRAMES 960u
#define BD_SLOTS 4u
#define BD_MAGIC 0x42444131u
typedef struct { unsigned magic, write_seq, read_seq, stop, ready, failed; short pcm[BD_SLOTS][BD_FRAMES*2]; } BD_Ring;
#define LOAD(p) __atomic_load_n((p),__ATOMIC_ACQUIRE)
#define STORE(p,v) __atomic_store_n((p),(v),__ATOMIC_RELEASE)
#endif
