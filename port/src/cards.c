/* cards.c: what the sound library calls for the cards the port doesn't have, and a few things of the PC.
 *
 * The port is a Sound Blaster 16 (audio.c), the first card of the game's setup. With another one in the
 * player's WACKY.CFG its driver fails to start, as on a PC without that card. */
#include <stdlib.h>
#include <string.h>

#include "port.h"

#define FAILS(name) int name(void) { return -1; }
#define NOTHING(name) void name(void) {}
#define MESSAGE(name) char *name(int code) { (void)code; return "The port has a Sound Blaster only."; }

/* Pro AudioSpectrum */
MESSAGE(PAS_ErrorString) FAILS(PAS_Init) FAILS(PAS_GetCardInfo) FAILS(PAS_SetMixMode) FAILS(PAS_GetPlaybackRate)
FAILS(PAS_BeginBufferedPlayback) FAILS(PAS_GetPCMVolume) FAILS(PAS_SetPCMVolume) FAILS(PAS_GetFMVolume)
FAILS(PAS_SaveMusicVolume) NOTHING(PAS_SetFMVolume) NOTHING(PAS_RestoreMusicVolume) NOTHING(PAS_StopPlayback)
NOTHING(PAS_Shutdown)
/* Sound Source */
MESSAGE(SS_ErrorString) FAILS(SS_Init) FAILS(SS_SetMixMode) FAILS(SS_BeginBufferedPlayback) NOTHING(SS_SetPort)
NOTHING(SS_StopPlayback) NOTHING(SS_Shutdown)
/* Gravis UltraSound */
MESSAGE(GUSWAVE_ErrorString) FAILS(GUSWAVE_Init) FAILS(GUSWAVE_PlayVOC) FAILS(GUSWAVE_VoicePlaying)
FAILS(GUSWAVE_Kill) FAILS(GUSWAVE_KillAllVoices) FAILS(GUSWAVE_SetPitch) FAILS(GUSWAVE_SetPan3D)
FAILS(GUSWAVE_GetVolume) NOTHING(GUSWAVE_SetVolume) NOTHING(GUSWAVE_SetCallBack) NOTHING(GUSWAVE_Shutdown)
FAILS(GUSMIDI_Init) FAILS(GUSMIDI_GetVolume) NOTHING(GUSMIDI_SetVolume) NOTHING(GUSMIDI_Shutdown)
NOTHING(GUSMIDI_NoteOn) NOTHING(GUSMIDI_NoteOff) NOTHING(GUSMIDI_ControlChange) NOTHING(GUSMIDI_ProgramChange)
NOTHING(GUSMIDI_PitchBend) FAILS(GUSMIDI_LoadPatch) NOTHING(GUSMIDI_ReleasePatches)
/* the PC's speaker */
MESSAGE(PCFX_ErrorString) FAILS(PCFX_Init) FAILS(PCFX_Shutdown) FAILS(PCFX_Play) FAILS(PCFX_Stop)
FAILS(PCFX_SoundPlaying) FAILS(PCFX_SetTotalVolume) FAILS(PCFX_GetTotalVolume) NOTHING(PCFX_SetCallBack)
/* MIDI, and its songs. The FM cards don't come here: the game has its own player for them, FMSONG.C. */
FAILS(MPU_Init) NOTHING(MPU_NoteOn) NOTHING(MPU_NoteOff) NOTHING(MPU_ControlChange) NOTHING(MPU_ProgramChange)
NOTHING(MPU_PitchBend) NOTHING(MPU_ChannelAftertouch) NOTHING(MPU_PolyAftertouch)
FAILS(MIDI_PlaySong) FAILS(MIDI_SetVolume) FAILS(MIDI_GetVolume) NOTHING(MIDI_SetMidiFuncs)
NOTHING(MIDI_SetLoopFlag) NOTHING(MIDI_ContinueSong) NOTHING(MIDI_PauseSong) NOTHING(MIDI_StopSong)
int MIDI_SongPlaying(void) { return 0; }

/* functions that Watcom has built in */
int min(int a, int b) { return a < b ? a : b; }
int max(int a, int b) { return a > b ? a : b; }

void ClearBuffer_DW(uint32_t *to, uint32_t value, int count)    /* _MULTIVC.H's `rep stosd` */
{
    while (count-- > 0)
        *to++ = value;
}

/* DOS memory, for the ring of sound buffers. It may not lie across a 64 KB border, as the DMA can't count past
 * one; MULTIVOC moves a ring that does, with sums that are only right below 16 MB. This one never does. */
int DPMI_GetDOSMemory(void **memory, int *descriptor, unsigned length)
{
    size_t size = (length + 0xffffu) & ~0xffffu;

    *memory = SDL_aligned_alloc(0x10000, size);
    if (!*memory)
        return -1;
    memset(*memory, 0, size);
    *descriptor = (int)(uintptr_t)*memory;
    return 0;
}

int DPMI_FreeDOSMemory(int descriptor)
{
    SDL_aligned_free((void *)(uintptr_t)descriptor);
    return 0;
}

/* locked against swapping, which an interrupt could not wait for */
int DPMI_LockMemory(void) { return 0; }
int DPMI_UnlockMemory(void) { return 0; }
int DPMI_LockMemoryRegion(void) { return 0; }
int DPMI_UnlockMemoryRegion(void) { return 0; }
