/*******************************************************************
** Simple audio engine for Breakout using OpenAL on macOS.
** Plays short WAV sound effects for bleep, solid, and powerup.
******************************************************************/

#include "audio_engine.h"

#include <OpenAL/al.h>
#include <OpenAL/alc.h>

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

namespace {

struct WavData {
    ALenum format;
    ALsizei size;
    ALsizei freq;
    unsigned char* data;
};

ALCdevice*  gDevice  = nullptr;
ALCcontext* gContext = nullptr;
bool        gInitialized = false;

ALuint gBufferBleep   = 0;
ALuint gBufferSolid   = 0;
ALuint gBufferPowerup = 0;

ALuint gSourceBleep   = 0;
ALuint gSourceSolid   = 0;
ALuint gSourcePowerup = 0;

bool   gMusicStarted  = false;

// Very small WAV loader (PCM 8/16-bit, mono/stereo).
bool LoadWavFile(const char* path, WavData& out)
{
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;

    char riff[4];
    std::fread(riff, 1, 4, f);
    if (std::strncmp(riff, "RIFF", 4) != 0) { std::fclose(f); return false; }

    std::fseek(f, 4, SEEK_CUR); // skip size

    char wave[4];
    std::fread(wave, 1, 4, f);
    if (std::strncmp(wave, "WAVE", 4) != 0) { std::fclose(f); return false; }

    // fmt chunk
    char fmt[4];
    std::fread(fmt, 1, 4, f);
    while (std::strncmp(fmt, "fmt ", 4) != 0) {
        // Skip unknown chunk
        uint32_t chunkSize = 0;
        std::fread(&chunkSize, 4, 1, f);
        std::fseek(f, chunkSize, SEEK_CUR);
        if (std::fread(fmt, 1, 4, f) != 4) { std::fclose(f); return false; }
    }

    uint32_t fmtSize = 0;
    std::fread(&fmtSize, 4, 1, f);

    uint16_t audioFormat = 0;
    uint16_t numChannels = 0;
    uint32_t sampleRate  = 0;
    uint32_t byteRate    = 0;
    uint16_t blockAlign  = 0;
    uint16_t bitsPerSample = 0;

    std::fread(&audioFormat,   2, 1, f);
    std::fread(&numChannels,   2, 1, f);
    std::fread(&sampleRate,    4, 1, f);
    std::fread(&byteRate,      4, 1, f);
    std::fread(&blockAlign,    2, 1, f);
    std::fread(&bitsPerSample, 2, 1, f);

    // Skip any extra fmt bytes
    if (fmtSize > 16) {
        std::fseek(f, fmtSize - 16, SEEK_CUR);
    }

    // data chunk
    char dataHeader[4];
    if (std::fread(dataHeader, 1, 4, f) != 4) { std::fclose(f); return false; }
    while (std::strncmp(dataHeader, "data", 4) != 0) {
        uint32_t chunkSize = 0;
        std::fread(&chunkSize, 4, 1, f);
        std::fseek(f, chunkSize, SEEK_CUR);
        if (std::fread(dataHeader, 1, 4, f) != 4) { std::fclose(f); return false; }
    }

    uint32_t dataSize = 0;
    std::fread(&dataSize, 4, 1, f);

    unsigned char* data = static_cast<unsigned char*>(std::malloc(dataSize));
    if (!data) { std::fclose(f); return false; }
    std::fread(data, 1, dataSize, f);
    std::fclose(f);

    ALenum format = 0;
    if (bitsPerSample == 8) {
        format = (numChannels == 1) ? AL_FORMAT_MONO8 : AL_FORMAT_STEREO8;
    } else if (bitsPerSample == 16) {
        format = (numChannels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;
    } else {
        std::free(data);
        return false;
    }

    out.format = format;
    out.size   = static_cast<ALsizei>(dataSize);
    out.freq   = static_cast<ALsizei>(sampleRate);
    out.data   = data;
    return true;
}

ALuint CreateBufferFromWav(const char* path)
{
    WavData wav{};
    if (!LoadWavFile(path, wav)) {
        return 0;
    }

    ALuint buffer = 0;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, wav.format, wav.data, wav.size, wav.freq);
    std::free(wav.data);
    return buffer;
}

void PlayOnSource(ALuint source, ALuint buffer)
{
    if (!source || !buffer) return;
    alSourceStop(source);
    alSourcei(source, AL_BUFFER, buffer);
    alSourcePlay(source);
}

} // anonymous namespace

namespace Audio {

void Init()
{
    if (gInitialized) return;

    gDevice = alcOpenDevice(nullptr);
    if (!gDevice) return;
    gContext = alcCreateContext(gDevice, nullptr);
    if (!gContext) {
        alcCloseDevice(gDevice);
        gDevice = nullptr;
        return;
    }
    alcMakeContextCurrent(gContext);

    // Load buffers
    gBufferBleep   = CreateBufferFromWav("audio/bleep.wav");
    gBufferSolid   = CreateBufferFromWav("audio/solid.wav");
    gBufferPowerup = CreateBufferFromWav("audio/powerup.wav");

    // Create sources
    alGenSources(1, &gSourceBleep);
    alGenSources(1, &gSourceSolid);
    alGenSources(1, &gSourcePowerup);

    gInitialized = true;
}

void Shutdown()
{
    if (!gInitialized) return;

    alDeleteSources(1, &gSourceBleep);
    alDeleteSources(1, &gSourceSolid);
    alDeleteSources(1, &gSourcePowerup);

    alDeleteBuffers(1, &gBufferBleep);
    alDeleteBuffers(1, &gBufferSolid);
    alDeleteBuffers(1, &gBufferPowerup);

    alcMakeContextCurrent(nullptr);
    if (gContext) {
        alcDestroyContext(gContext);
        gContext = nullptr;
    }
    if (gDevice) {
        alcCloseDevice(gDevice);
        gDevice = nullptr;
    }

    gInitialized = false;
}

void PlayMusic()
{
#if defined(__APPLE__)
    // Fire-and-forget background music using macOS 'afplay'.
    // This is a simple best-effort implementation and does not loop automatically.
    if (gMusicStarted) return;
    gMusicStarted = true;
    std::system("afplay \"audio/breakout.mp3\" -v 0.7 &");
#endif
}

void PlayBleep()
{
    if (!gInitialized) Init();
    PlayOnSource(gSourceBleep, gBufferBleep);
}

void PlaySolid()
{
    if (!gInitialized) Init();
    PlayOnSource(gSourceSolid, gBufferSolid);
}

void PlayPowerup()
{
    if (!gInitialized) Init();
    PlayOnSource(gSourcePowerup, gBufferPowerup);
}

} // namespace Audio


