/* audio.c: the sound card, a Sound Blaster 16 with its OPL2.
 *
 * The sound library (src/ass) runs as it is, down to its card drivers. Music: the game's FM player writes
 * the OPL2's registers, which Nuked OPL3 plays. Effects: MULTIVOC mixes them into a ring of buffers that
 * the card's DMA reads, and refills a part each time the card raises its interrupt. BLASTER_* here is that
 * card, in the place of the driver BLASTOLD.C.
 *
 * The game, the timer and SDL's audio thread all get here: the interrupt lock keeps them apart. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "blaster.h"
#include "opl3.h"
#include "port.h"

#define RATE 49716                      /* the OPL's own: 14.318 MHz / 288 */

static opl3_chip opl;
static uint8_t opl_register;
static SDL_AudioStream *output;
static FILE *wav;
static uint64_t wav_frames;

static struct {
    bool playing;
    const uint8_t *ring;
    unsigned size, part, at, rate, mode, frame;
    void (*interrupt)(void);
    double phase;
    int last[2], next[2];               /* the samples around `phase` */
} card;

static struct mixer { int volume; double gain; } voice = { 0xf8, 1.0 }, music = { 0xf8, 1.0 };

/* ---- the Sound Blaster, as MULTIVOC.C and MUSIC.C call it */

BLASTER_CONFIG BLASTER_Config = { 0x220, 6, 7, 1, 5, 0x330, 0 };
int BLASTER_ErrorCode = BLASTER_Ok;

char *BLASTER_ErrorString(int code) { (void)code; return "Sound Blaster error."; }
int BLASTER_GetEnv(BLASTER_CONFIG *config) { *config = BLASTER_Config; return BLASTER_Ok; }
int BLASTER_SetCardSettings(BLASTER_CONFIG config) { BLASTER_Config = config; return BLASTER_Ok; }
int BLASTER_GetCardSettings(BLASTER_CONFIG *config) { *config = BLASTER_Config; return BLASTER_Ok; }
int BLASTER_GetCardInfo(int *bits, int *channels) { *bits = 16; *channels = 2; return BLASTER_Ok; }
int BLASTER_Init(void) { return BLASTER_Ok; }
void BLASTER_Shutdown(void) { BLASTER_StopPlayback(); }
unsigned BLASTER_GetPlaybackRate(void) { return card.rate; }

int BLASTER_SetMixMode(int mode)
{
    card.mode = (unsigned)mode & STEREO_16BIT;
    return (int)card.mode;
}

int BLASTER_BeginBufferedPlayback(char *buffer, int size, int divisions, unsigned rate, int mode,
                                  void (*interrupt)(void))
{
    irq_lock();
    card.ring = (const uint8_t *)buffer;
    card.size = (unsigned)size;
    card.part = (unsigned)(size / divisions);
    card.at = 0;
    card.rate = rate;
    card.mode = (unsigned)mode & STEREO_16BIT;
    card.frame = (card.mode & SIXTEEN_BIT ? 2u : 1u) * (card.mode & STEREO ? 2u : 1u);
    card.interrupt = interrupt;
    card.phase = 0;
    memset(card.last, 0, sizeof card.last);
    memset(card.next, 0, sizeof card.next);
    card.playing = true;
    irq_unlock();
    return BLASTER_Ok;
}

void BLASTER_StopPlayback(void)
{
    irq_lock();
    card.playing = false;
    irq_unlock();
}

/* The card's mixer: 32 steps of 2 dB, and the lowest is off. MUSIC.C sets the music's volume here too. */
int BLASTER_CardHasMixer(void) { return 1; }

static int set_volume(struct mixer *m, int volume)
{
    irq_lock();
    m->volume = SDL_clamp(volume, 0, 255) & 0xf8;
    m->gain = m->volume ? pow(10.0, ((m->volume >> 3) - 31) / 10.0) : 0.0;
    irq_unlock();
    return BLASTER_Ok;
}

int BLASTER_GetVoiceVolume(void) { return voice.volume; }
int BLASTER_SetVoiceVolume(int volume) { return set_volume(&voice, volume); }
int BLASTER_GetMidiVolume(void) { return music.volume; }
int BLASTER_SetMidiVolume(int volume) { return set_volume(&music, volume); }
void BLASTER_SaveMidiVolume(void) {}    /* for the programs that come after the game */
void BLASTER_RestoreMidiVolume(void) {}

/* one sample out of the ring. Those of 16 bits have their zero at 0x8000: that is what this revision of
 * MULTIVOC writes, and how the original sounds under DOSBox-X (findings/executables.md). */
static void card_read(int sample[2])
{
    const uint8_t *p = card.ring + card.at;
    int channels = card.mode & STEREO ? 2 : 1;

    for (int c = 0; c < 2; c++) {
        int i = c % channels;

        sample[c] = card.mode & SIXTEEN_BIT ? (p[2 * i] | p[2 * i + 1] << 8) - 0x8000 : (p[i] - 0x80) * 256;
    }
    card.at += card.frame;
    if (card.at % card.part == 0) {
        card.at %= card.size;
        card.interrupt();
    }
}

static void render(int16_t *to, unsigned frames)
{
    irq_lock();
    OPL3_GenerateStream(&opl, to, frames);
    for (unsigned i = 0; i < frames * 2; i++)
        to[i] = (int16_t)(to[i] * music.gain);
    for (; frames && card.playing; frames--) {
        card.phase += (double)card.rate / RATE;
        for (; card.phase >= 1.0 && card.playing; card.phase -= 1.0) {
            memcpy(card.last, card.next, sizeof card.last);
            card_read(card.next);
        }
        for (int c = 0; c < 2; c++, to++) {
            double v = card.last[c] + (card.next[c] - card.last[c]) * card.phase;

            *to = (int16_t)SDL_clamp(*to + (int)(v * voice.gain), -32768, 32767);
        }
    }
    irq_unlock();
}

/* ---- the OPL2 */

void opl_write(unsigned port, unsigned value)
{
    irq_lock();
    if (port == 0x388)
        opl_register = (uint8_t)value;
    else
        OPL3_WriteRegBuffered(&opl, opl_register, (uint8_t)value);
    irq_unlock();
}

/* ---- out */

static void SDLCALL feed(void *unused, SDL_AudioStream *stream, int bytes, int total)
{
    int16_t block[2 * 512];

    (void)unused;
    (void)total;
    while (bytes > 0) {
        unsigned frames = SDL_min((unsigned)bytes / 4 + 1, 512);

        render(block, frames);
        SDL_PutAudioStreamData(stream, block, (int)frames * 4);
        bytes -= (int)frames * 4;
    }
}

/* play: through SDL. wav: into a file, in step with the clock, for the tests. Neither: silence. */
void audio_start(bool play, const char *path)
{
    OPL3_Reset(&opl, RATE);
    if (path) {
        wav = fopen(path, "wb");
        if (!wav)
            die("Can't write %s", path);
        fseek(wav, 44, SEEK_SET);
    } else if (play) {
        SDL_AudioSpec spec = { SDL_AUDIO_S16LE, 2, RATE };

        SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
        if (SDL_InitSubSystem(SDL_INIT_AUDIO))
            output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, NULL);
        if (output)
            SDL_ResumeAudioStreamDevice(output);
        else
            fprintf(stderr, "No sound: %s\n", SDL_GetError());
    }
}

void audio_record(uint64_t ns)          /* on the timer's thread */
{
    int16_t block[2 * 1024];

    irq_lock();
    while (wav && wav_frames < ns * RATE / SDL_NS_PER_SECOND) {
        unsigned n = (unsigned)SDL_min(ns * RATE / SDL_NS_PER_SECOND - wav_frames, 1024);

        render(block, n);
        fwrite(block, 4, n, wav);
        wav_frames += n;
    }
    irq_unlock();
}

void audio_stop(void)
{
    if (output)                         /* without the lock: it waits for feed(), which takes it */
        SDL_DestroyAudioStream(output);
    output = NULL;
    irq_lock();
    if (wav) {
        uint32_t bytes = (uint32_t)wav_frames * 4;
        struct {
            char riff[4]; uint32_t size; char wave[8]; uint32_t sixteen;
            uint16_t pcm, channels; uint32_t rate, second; uint16_t frame, bits; char data[4]; uint32_t bytes;
        } h = { "RIFF", 36 + bytes, "WAVEfmt ", 16, 1, 2, RATE, RATE * 4, 4, 16, "data", bytes };

        fseek(wav, 0, SEEK_SET);
        fwrite(&h, sizeof h, 1, wav);
        fclose(wav);
        wav = NULL;
    }
    irq_unlock();
}
