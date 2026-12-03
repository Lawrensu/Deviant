#pragma once

#include <string>

// Player settings, kept apart from the save: they belong to the player, not the run
const int DISPLAY_MODES = 4;   // 0: 1280 x 720, 1: 1600 x 900, 2: 1920 x 1080 (all windowed), 3: fullscreen
const int VOLUME_STEP = 10;

class Settings
{
public:
    int musicVolume;    // 0 to 100
    int soundVolume;    // 0 to 100, sound effects and voice lines
    int displayMode;    // 0 to DISPLAY_MODES - 1

    Settings();         // defaults: music 70, sound 80, display 0

    bool load();        // save/settings.cfg beside the executable, false when missing, unknown keys ignored, bad or out of range values keep the default
    bool write();       // creates save/ if needed, false when it cannot write

    static std::string displayName(int mode);   // "Windowed 1280 x 720", "Windowed 1600 x 900", "Windowed 1920 x 1080", "Fullscreen"
    static int displayWidth(int mode);          // 1280, 1600, 1920 for the windowed modes, 0 for fullscreen
    static int displayHeight(int mode);         // 720, 900, 1080, 0 for fullscreen

private:
    std::string path();
};
