#include "Settings.h"
#include "Sandbox.h"

#include <filesystem>
#include <fstream>

const int DEFAULT_MUSIC_VOLUME = 70;
const int DEFAULT_SOUND_VOLUME = 80;
const int DEFAULT_DISPLAY_MODE = 0;
const int MAX_VOLUME = 100;

// Width and height of each display mode, fullscreen is 0 because the monitor decides
const int MODE_WIDTHS[DISPLAY_MODES] = { 1280, 1600, 1920, 0 };
const int MODE_HEIGHTS[DISPLAY_MODES] = { 720, 900, 1080, 0 };

// A whole number made only of digits, false when the text is anything else
static bool readNumber(const std::string& text, int& number)
{
    // Up to 6 digits keeps the value far from overflowing an int
    if (text == "" || text.size() > 6)
    {
        return false;
    }

    int result = 0;

    for (int i = 0; i < (int)text.size(); i++)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return false;
        }

        result = result * 10 + (text[i] - '0');
    }

    number = result;
    return true;
}

Settings::Settings() :
    musicVolume(DEFAULT_MUSIC_VOLUME),
    soundVolume(DEFAULT_SOUND_VOLUME),
    displayMode(DEFAULT_DISPLAY_MODE) {}

std::string Settings::path()
{
    return (std::filesystem::path(Sandbox::gameFolder()) / "save" / "settings.cfg").string();
}

std::string Settings::displayName(int mode)
{
    if (mode == 0)
    {
        return "Windowed 1280 x 720";
    }

    if (mode == 1)
    {
        return "Windowed 1600 x 900";
    }

    if (mode == 2)
    {
        return "Windowed 1920 x 1080";
    }

    return "Fullscreen";
}

int Settings::displayWidth(int mode)
{
    if (mode < 0 || mode >= DISPLAY_MODES)
    {
        return 0;
    }

    return MODE_WIDTHS[mode];
}

int Settings::displayHeight(int mode)
{
    if (mode < 0 || mode >= DISPLAY_MODES)
    {
        return 0;
    }

    return MODE_HEIGHTS[mode];
}

bool Settings::write()
{
    std::string text = "";
    text = text + "music_volume=" + std::to_string(musicVolume) + "\n";
    text = text + "sound_volume=" + std::to_string(soundVolume) + "\n";
    text = text + "display_mode=" + std::to_string(displayMode) + "\n";

    // Create save/ when it is missing
    std::filesystem::path file(path());
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(), error);

    if (error)
    {
        return false;
    }

    std::ofstream output(file);

    // Locked or read only
    if (!output.is_open())
    {
        return false;
    }

    output << text;
    return output.good();
}

bool Settings::load()
{
    std::ifstream input(path());

    if (!input.is_open())
    {
        return false;
    }

    std::string line;

    while (std::getline(input, line))
    {
        // A file edited on Windows may end its lines with a carriage return
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        size_t equals = line.find('=');

        // Not a key=value line
        if (equals == std::string::npos)
        {
            continue;
        }

        std::string key = line.substr(0, equals);
        std::string value = line.substr(equals + 1);
        int number = 0;

        // A bad or out of range value keeps the default
        if (!readNumber(value, number))
        {
            continue;
        }

        if (key == "music_volume")
        {
            if (number <= MAX_VOLUME)
            {
                musicVolume = number;
            }
        }
        else if (key == "sound_volume")
        {
            if (number <= MAX_VOLUME)
            {
                soundVolume = number;
            }
        }
        else if (key == "display_mode")
        {
            if (number < DISPLAY_MODES)
            {
                displayMode = number;
            }
        }
    }

    return true;
}
