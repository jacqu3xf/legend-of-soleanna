#pragma once

struct EmbeddedPlayer 
{
    // Arbitrarily picked volume to match the mixing in the original game.
    static constexpr float MUSIC_VOLUME = 0.5f;
    static constexpr float EFFECTS_VOLUME = 0.2f;

    static inline bool s_isActive = false;

    // The installer has its own volume, so that the game's settings stay as they are.
    static inline float s_musicVolume = 0.3f;
    static inline bool s_isMusicOn = true;

    static void Init();
    static void Play(const char *name);
    static void PlayMusic();
    static void UpdateMusicVolume();
    static void FadeOutMusic();
    static void Shutdown();
};
