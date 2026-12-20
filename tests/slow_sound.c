/*
 * Preloaded into the built program by test_voice_binary.c, in place of a sound device whose buffer is full: playing takes
 * as long as the sound lasts and says "playing" on stderr. Closing a device meanwhile ends the program with exit 99.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdatomic.h>
#include <unistd.h>

static atomic_int playing;

long snd_pcm_writei(void *pcm, const void *buf, unsigned long frames)
{
    (void)pcm;
    (void)buf;
    playing = 1;
    (void)!write(2, "playing\n", 8);
    usleep(frames * 1000 / 8);                    /* 8000 frames a second */
    playing = 0;
    return (long)frames;
}

int snd_pcm_close(void *pcm)
{
    if (playing)
        _exit(99);
    return ((int (*)(void *))dlsym(RTLD_NEXT, "snd_pcm_close"))(pcm);
}
