/* SDL2/SDL.h (compat do Xbox 360): so o que o audio.c do segagenesisrecomp usa de audio e relogio, sobre o xsdk. */
#ifndef B360_SDL_SHIM_H
#define B360_SDL_SHIM_H
#include <stdint.h>
#include <string.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef uint8_t Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int16_t Sint16;
typedef uint32_t SDL_AudioDeviceID;
#define AUDIO_S16SYS 0x9010
#define SDL_AUDIO_ALLOW_FREQUENCY_CHANGE 1
typedef void (*SDL_AudioCallback)(void *userdata, Uint8 *stream, int len);
typedef struct SDL_AudioSpec {
	int freq;
	Uint16 format;
	Uint8 channels;
	Uint8 silence;
	Uint16 samples;
	Uint32 size;
	SDL_AudioCallback callback;
	void *userdata;
} SDL_AudioSpec;
#define SDL_memset memset
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *name, int iscapture, const SDL_AudioSpec *want, SDL_AudioSpec *got, int allowed);
void SDL_CloseAudioDevice(SDL_AudioDeviceID dev);
void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on);
void SDL_LockAudioDevice(SDL_AudioDeviceID dev);
void SDL_UnlockAudioDevice(SDL_AudioDeviceID dev);
Uint32 SDL_GetQueuedAudioSize(SDL_AudioDeviceID dev);
const char *SDL_GetError(void);
Uint64 SDL_GetPerformanceCounter(void);
Uint64 SDL_GetPerformanceFrequency(void);
void SDL_Delay(Uint32 ms);
/* volume mestre (menu) e nivel de saida, lidos pela thread de audio */
void b360_audio_set_gain(float gain);
void b360_audio_stats(unsigned *played, unsigned *silent);
#ifdef __cplusplus
}
#endif
#endif
