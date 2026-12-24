/* Implementacao do SDL2/SDL.h de compat sobre xsdk_audio: uma thread alimenta quadros de 256 amostras a 48 kHz. */
#include "SDL2/SDL.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "xsdk/audio.h"
#include "xsdk/kernel.h"
#include "xsdk/thread.h"

static SDL_AudioCallback s_cb;
static void *s_user;
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static volatile int s_paused = 1;
static volatile int s_stop;
static volatile int s_open;
static HANDLE s_thread;
static volatile float s_gain = 1.0f;
static volatile unsigned s_frames_played;
static volatile unsigned s_frames_silent;

void b360_audio_set_gain(float gain) { s_gain = gain; }
void b360_audio_stats(unsigned *played, unsigned *silent)
{
	if (played) *played = s_frames_played;
	if (silent) *silent = s_frames_silent;
}

static uint32_t feeder(void *context)
{
	(void)context;
	static int16_t pcm[XSDK_AUDIO_FRAME_SAMPLES * 2];
	while (!s_stop) {
		float *frame = NULL;
		NTSTATUS status = xsdk_audio_next_frame(200, &frame);
		if (status == STATUS_INVALID_HANDLE)
			break;
		if (!NT_SUCCESS(status) || !frame)
			continue;
		float *fl = frame + XSDK_AUDIO_FRONT_LEFT * XSDK_AUDIO_FRAME_SAMPLES;
		float *fr = frame + XSDK_AUDIO_FRONT_RIGHT * XSDK_AUDIO_FRAME_SAMPLES;
		memset(frame, 0, sizeof(float) * XSDK_AUDIO_FRAME_FLOATS);
		if (!s_paused && s_cb) {
			pthread_mutex_lock(&s_lock);
			s_cb(s_user, (Uint8 *)pcm, (int)sizeof pcm);
			pthread_mutex_unlock(&s_lock);
			const float k = s_gain / 32768.0f;
			for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) {
				fl[i] = (float)pcm[i * 2] * k;
				fr[i] = (float)pcm[i * 2 + 1] * k;
			}
			s_frames_played++;
		} else {
			s_frames_silent++;
		}
		xsdk_audio_queue_frame();
	}
	return 0;
}

SDL_AudioDeviceID SDL_OpenAudioDevice(const char *name, int iscapture, const SDL_AudioSpec *want, SDL_AudioSpec *got, int allowed)
{
	(void)name; (void)iscapture; (void)allowed;
	if (s_open)
		return 1;
	NTSTATUS status = xsdk_audio_open(0);
	if (!NT_SUCCESS(status)) {
		fprintf(stderr, "audio: xsdk_audio_open falhou: 0x%08X\n", (unsigned)status);
		return 0;
	}
	s_cb = want->callback;
	s_user = want->userdata;
	s_stop = 0;
	s_paused = 1;
	/* a thread de hardware 5: longe da thread do jogo (2) e da de render (1/3) */
	status = xsdk_thread_create_on(&s_thread, 0, feeder, NULL, 5);
	if (!NT_SUCCESS(status)) {
		fprintf(stderr, "audio: feeder nao iniciou: 0x%08X\n", (unsigned)status);
		return 0;
	}
	if (got) {
		*got = *want;
		got->freq = XSDK_AUDIO_RATE_HZ;
		got->samples = XSDK_AUDIO_FRAME_SAMPLES;
		got->channels = 2;
	}
	s_open = 1;
	return 1;
}

void SDL_CloseAudioDevice(SDL_AudioDeviceID dev)
{
	(void)dev;
	if (!s_open)
		return;
	s_stop = 1;
	s_open = 0;
}

void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on) { (void)dev; s_paused = pause_on; }
void SDL_LockAudioDevice(SDL_AudioDeviceID dev) { (void)dev; pthread_mutex_lock(&s_lock); }
void SDL_UnlockAudioDevice(SDL_AudioDeviceID dev) { (void)dev; pthread_mutex_unlock(&s_lock); }
Uint32 SDL_GetQueuedAudioSize(SDL_AudioDeviceID dev) { (void)dev; return 0; }
const char *SDL_GetError(void) { return "xsdk"; }

Uint64 SDL_GetPerformanceCounter(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (Uint64)ts.tv_sec * 1000000000ull + (Uint64)ts.tv_nsec;
}
Uint64 SDL_GetPerformanceFrequency(void) { return 1000000000ull; }
void SDL_Delay(Uint32 ms)
{
	struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}
