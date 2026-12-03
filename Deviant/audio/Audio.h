#pragma once

#include <string>

#include "raylib.h"
#include "../structures/HashTable.h"
#include "../structures/Queue.h"

class Game;

// Background music for each screen, and the sounds the game queues
// raylib opens the audio device and plays the files, a missing file is skipped
class Audio
{
public:
    Audio();

    // Open the audio device and load every file in assets/audio that exists, after the window opens
    void load();
    void unload();

    // Ask for this music, the same name keeps playing, a missing name is silence
    // The old track fades out first, then the new one fades in (see update)
    void playMusic(const std::string& name);

    // Take the game's queued sounds: effects play now, voice lines wait their turn
    void takeSounds(Game& game);

    // Once a frame: feed the music stream and start the next voice line when the last one ends
    void update();

    // Volumes from the settings, 0 to 100 each, music scales the fade, sound covers effects and voice lines
    void setVolumes(int music, int sound);

    // A voice line is playing or waiting
    bool voiceBusy();

private:
    HashTable<Sound> sounds;      // file name without its extension to the loaded effect or voice line
    HashTable<Music> music;       // file name without its extension to the loaded music stream
    std::string currentMusic;     // the track playing now, "" when silent
    std::string nextMusic;        // the track the game asked for, the music fades to it
    float musicVolume;            // 0 to 1, falls to 0 before a switch and rises after
    float musicLevel;             // 0 to 1, the music setting, scales the fade
    float soundLevel;             // 0 to 1, the sound setting, for effects and voice lines
    Queue<std::string> voices;    // voice lines waiting, so two never overlap
    std::string playingVoice;     // "" when none

    bool voicePlaying();
};
