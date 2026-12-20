/*
 * Preloaded into the built program by test_voice_binary.c, in place of two sound devices. One whose buffer is full:
 * playing takes as long as the sound lasts and says "playing" on stderr. Closing a device meanwhile ends the program
 * with exit 99. And a microphone that stalls: it never has a sample and says "recording" on stderr at the first read;
 * as in ALSA, a read waits for samples unless the device was opened non-blocking. With SLOW_SOUND_NO_MIC set the
 * microphone does not open, and a read of a device that did not open ends the program with exit 98.
 */
#define _GNU_SOURCE
#include <alsa/asoundlib.h>
#include <dlfcn.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <unistd.h>

static atomic_int playing, recording, mic_mode;

int snd_pcm_open(snd_pcm_t **pcm, const char *name, snd_pcm_stream_t dir, int mode)
{
    if (dir == SND_PCM_STREAM_CAPTURE && getenv("SLOW_SOUND_NO_MIC"))
        return -ENODEV;
    if (dir == SND_PCM_STREAM_CAPTURE)
        mic_mode = mode;
    int (*real)(snd_pcm_t **, const char *, snd_pcm_stream_t, int) = dlsym(RTLD_NEXT, "snd_pcm_open");
    return real(pcm, name, dir, mode);
}

snd_pcm_sframes_t snd_pcm_readi(snd_pcm_t *pcm, void *buf, snd_pcm_uframes_t frames)
{
    (void)buf;
    (void)frames;
    if (!pcm)
        _exit(98);
    if (!atomic_exchange(&recording, 1))
        (void)!write(2, "recording\n", 10);
    while (!(mic_mode & SND_PCM_NONBLOCK))
        pause();
    return -EAGAIN;
}

snd_pcm_sframes_t snd_pcm_writei(snd_pcm_t *pcm, const void *buf, snd_pcm_uframes_t frames)
{
    (void)pcm;
    (void)buf;
    playing = 1;
    (void)!write(2, "playing\n", 8);
    usleep(frames * 1000 / 8);                    /* 8000 frames a second */
    playing = 0;
    return (snd_pcm_sframes_t)frames;
}

int snd_pcm_close(snd_pcm_t *pcm)
{
    if (playing)
        _exit(99);
    return ((int (*)(snd_pcm_t *))dlsym(RTLD_NEXT, "snd_pcm_close"))(pcm);
}
