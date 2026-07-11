#include "sdl/sound.h"

#include <SDL3/SDL.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

#define AUDIO_SAMPLE_RATE 48000
#define BEEP_FREQUENCY_HZ 440.0f
#define BEEP_AMPLITUDE 0.20f
#define AUDIO_CHUNK_SAMPLES 512

static SDL_AudioStream *audio_stream = NULL;
static atomic_bool beep_enabled = ATOMIC_VAR_INIT(false);
static float phase = 0.0f;

static void sound_log_error(const char *message) {
    fprintf(stderr, "[CHIP-8 EMU]: %s: %s\n", message, SDL_GetError());
}

// SDL calls this when the audio device needs more samples.
static void SDLCALL sound_audio_callback(
    void *userdata,
    SDL_AudioStream *stream,
    int additional_amount,
    int total_amount
) {
    (void)userdata;
    (void)total_amount;

    int samples_remaining = additional_amount / (int)sizeof(float);
    float samples[AUDIO_CHUNK_SAMPLES];

    while(samples_remaining > 0) {
        // Fill small chunks so we don't need a large stack buffer.
        int chunk_samples = samples_remaining;
        if(chunk_samples > AUDIO_CHUNK_SAMPLES) {
            chunk_samples = AUDIO_CHUNK_SAMPLES;
        }

        bool enabled = atomic_load(&beep_enabled);
        for(int i = 0; i < chunk_samples; i++) {
            if(enabled) {
                // CHIP-8 only needs a simple tone, so a square wave is enough.
                samples[i] = (phase < 0.5f) ? BEEP_AMPLITUDE : -BEEP_AMPLITUDE;
                phase += BEEP_FREQUENCY_HZ / AUDIO_SAMPLE_RATE;
                if(phase >= 1.0f) {
                    phase -= 1.0f;
                }
            } else {
                // Keep audio flowing with silence while the sound timer is zero.
                samples[i] = 0.0f;
                phase = 0.0f;
            }
        }

        SDL_PutAudioStreamData(stream, samples, chunk_samples * (int)sizeof(float));
        samples_remaining -= chunk_samples;
    }
}

bool sdl_sound_init(void) {
    // Audio is separate from video, so initialize the SDL audio subsystem too.
    if(!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        sound_log_error("Could not initialize SDL audio");
        return false;
    }

    // Use a simple mono float stream. SDL can convert this to the real device.
    SDL_AudioSpec spec = {
        .format = SDL_AUDIO_F32,
        .channels = 1,
        .freq = AUDIO_SAMPLE_RATE
    };

    audio_stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &spec,
        sound_audio_callback,
        NULL
    );
    if(audio_stream == NULL) {
        sound_log_error("Could not open SDL audio stream");
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    // SDL opens the stream paused; resume it so callbacks can start.
    if(!SDL_ResumeAudioStreamDevice(audio_stream)) {
        sound_log_error("Could not resume SDL audio stream");
        sdl_sound_shutdown();
        return false;
    }

    return true;
}

void sdl_sound_shutdown(void) {
    // Stop producing tone before destroying the stream.
    atomic_store(&beep_enabled, false);

    if(audio_stream != NULL) {
        SDL_DestroyAudioStream(audio_stream);
        audio_stream = NULL;
    }

    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void sdl_sound_set_enabled(bool enabled) {
    // This can be read by SDL's audio thread, so store it atomically.
    atomic_store(&beep_enabled, enabled);
}
