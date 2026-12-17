/* std/audio's miniaudio settings (ours, not miniaudio's): included before
   miniaudio.h, in every unit that sees it. A module's own #define would be
   renamed (cl_module_audio_...), so they live in this C header. */
#ifndef STD_AUDIO_CONFIG_H
#define STD_AUDIO_CONFIG_H
#define MA_NO_ENCODING      /* no writing of audio files */
#define MA_NO_GENERATION    /* no waveform / noise generators: c-like code makes its own */
#endif
