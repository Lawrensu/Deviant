#include "Audio.h"
#include "../game/Game.h"
#include "../game/Sandbox.h"

// Seconds for the music to fade out, and again to fade in
const float MUSIC_FADE_SECONDS = 1.5f;

// Every file the game can play, listed in notes/assets.md
const int MUSIC_COUNT = 7;
const char* MUSIC_NAMES[MUSIC_COUNT] = {
    "music_title", "music_act1", "music_act2", "music_act3", "music_reveal", "music_final_battle", "music_ending"
};

const int SOUND_COUNT = 23;
const char* SOUND_NAMES[SOUND_COUNT] = {
    "sfx_key", "sfx_move", "sfx_fragment", "sfx_barrier_break", "sfx_wrong_chain", "sfx_detection", "sfx_rewind", "sfx_caught",
    "fable_entry", "fable_block", "fable_recognise", "fable_reveal", "fable_truth", "fable_contained", "fable_escaped",
    "astra_active", "astra_hunt", "astra_catch", "astra_recognise", "astra_reveal", "astra_truth", "astra_contained", "astra_escaped"
};

// The folder inside assets/audio that holds a file, chosen by the start of its name
static std::string audioFolder(const std::string& fileName)
{
    if (fileName.rfind("music_", 0) == 0)
    {
        return "bgm";
    }

    if (fileName.rfind("sfx_", 0) == 0)
    {
        return "sfx";
    }

    if (fileName.rfind("fable_", 0) == 0)
    {
        return "fable";
    }

    return "astra";
}

// The full path of a file in the audio folder beside the executable
static std::string audioPath(const std::string& fileName)
{
    return Sandbox::gameFolder() + "/assets/audio/" + audioFolder(fileName) + "/" + fileName;
}

Audio::Audio() : currentMusic(""), nextMusic(""), musicVolume(0.0f), musicLevel(0.7f), soundLevel(0.8f), playingVoice("") {}

void Audio::load()
{
    InitAudioDevice();

    // Hash table: each file that exists, found by its name when the game asks for it
    for (int i = 0; i < MUSIC_COUNT; i++)
    {
        std::string path = audioPath(std::string(MUSIC_NAMES[i]) + ".ogg");

        if (FileExists(path.c_str()))
        {
            music.insert(MUSIC_NAMES[i], LoadMusicStream(path.c_str()));
        }
    }

    for (int i = 0; i < SOUND_COUNT; i++)
    {
        std::string path = audioPath(std::string(SOUND_NAMES[i]) + ".wav");

        if (FileExists(path.c_str()))
        {
            sounds.insert(SOUND_NAMES[i], LoadSound(path.c_str()));
        }
    }
}

void Audio::unload()
{
    for (int i = 0; i < MUSIC_COUNT; i++)
    {
        Music* stream = music.find(MUSIC_NAMES[i]);

        if (stream != nullptr)
        {
            UnloadMusicStream(*stream);
        }
    }

    for (int i = 0; i < SOUND_COUNT; i++)
    {
        Sound* sound = sounds.find(SOUND_NAMES[i]);

        if (sound != nullptr)
        {
            UnloadSound(*sound);
        }
    }

    CloseAudioDevice();
}

void Audio::playMusic(const std::string& name)
{
    // Only record the request, update() fades to it
    nextMusic = name;
}

void Audio::takeSounds(Game& game)
{
    // Queue: the game's sounds in the order they happened
    while (!game.sounds.isEmpty())
    {
        std::string name = game.sounds.dequeue();

        // Effects start "sfx_" and play at once, every other name is a voice line
        if (name.rfind("sfx_", 0) == 0)
        {
            Sound* effect = sounds.find(name);

            if (effect != nullptr)
            {
                SetSoundVolume(*effect, soundLevel);
                PlaySound(*effect);
            }
        }
        else
        {
            voices.enqueue(name);
        }
    }
}

void Audio::update()
{
    float dt = GetFrameTime();

    if (currentMusic != nextMusic)
    {
        // Asking for silence stops the track at once, no fade
        if (nextMusic.empty())
        {
            Music* stopping = music.find(currentMusic);

            if (stopping != nullptr)
            {
                StopMusicStream(*stopping);
            }

            musicVolume = 0.0f;
            currentMusic = "";
        }
        // Fade the old track out, nothing playing means switch at once
        else if (currentMusic.empty())
        {
            musicVolume = 0.0f;
        }
        else
        {
            musicVolume -= dt / MUSIC_FADE_SECONDS;
        }

        if (musicVolume <= 0.0f)
        {
            musicVolume = 0.0f;

            Music* old = music.find(currentMusic);

            if (old != nullptr)
            {
                StopMusicStream(*old);
            }

            currentMusic = nextMusic;
            Music* next = music.find(currentMusic);

            if (next != nullptr)
            {
                SetMusicVolume(*next, 0.0f);
                PlayMusicStream(*next);
            }
        }
    }
    else
    {
        // Fade the track in
        musicVolume += dt / MUSIC_FADE_SECONDS;

        if (musicVolume > 1.0f)
        {
            musicVolume = 1.0f;
        }
    }

    Music* playing = music.find(currentMusic);

    if (playing != nullptr)
    {
        SetMusicVolume(*playing, musicVolume * musicLevel);
        UpdateMusicStream(*playing);
    }

    if (voicePlaying())
    {
        return;
    }

    playingVoice = "";

    // Queue: the next voice line, a missing file is skipped
    while (!voices.isEmpty())
    {
        std::string name = voices.dequeue();
        Sound* voice = sounds.find(name);

        if (voice != nullptr)
        {
            SetSoundVolume(*voice, soundLevel);
            PlaySound(*voice);
            playingVoice = name;
            return;
        }
    }
}

bool Audio::voiceBusy()
{
    if (voicePlaying())
    {
        return true;
    }

    return !voices.isEmpty();
}

bool Audio::voicePlaying()
{
    Sound* voice = sounds.find(playingVoice);

    if (voice == nullptr)
    {
        return false;
    }

    return IsSoundPlaying(*voice);
}

void Audio::setVolumes(int music, int sound)
{
    musicLevel = music / 100.0f;
    soundLevel = sound / 100.0f;
}
