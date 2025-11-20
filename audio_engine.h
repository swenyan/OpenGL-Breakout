/*******************************************************************
** Simple audio engine for Breakout using OpenAL on macOS.
******************************************************************/
#pragma once

namespace Audio {
    // Initialize OpenAL device, context, and load sound buffers.
    void Init();
    // Shut down OpenAL and free resources.
    void Shutdown();

    // Background music (simple external player on macOS, best-effort).
    void PlayMusic();

    // Sound effects
    void PlayBleep();
    void PlaySolid();
    void PlayPowerup();
}


