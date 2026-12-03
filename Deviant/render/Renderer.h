#pragma once

#include <string>

#include "raylib.h"
#include "AsciiArt.h"
#include "../structures/SinglyLinkedList.h"
#include "../game/Settings.h"

class Game;

const int LOG_LINES = 8;   // message lines shown at a time
const int LOG_HISTORY = 200;   // message lines kept, the player can scroll back through them

// Draws every screen in the raylib window: art panel, status bar, side panel, message log, input line
class Renderer
{
public:
    std::string typing;   // the line being typed, moved to Game::input on Enter

    Renderer();

    // Fonts and art, after the window opens
    void load();
    void unload();

    // Move the game's new messages into the log, the oldest lines drop off
    void takeMessages(Game& game);

    // Empty the log, when a run starts from the title
    void clearLog();

    // Scroll the log view, positive lines go back to older messages, clamped to the history
    void scrollLog(int lines);

    // A run or an act starts: the picture fades in from black with a short glitch, act 0 shows no title
    void startTransition(int act);

    // Every screen is drawn at 1280 x 720 into a texture, endFrame scales it to the window
    void beginFrame();
    void endFrame();

    void drawTitle(const std::string& lastEnding, bool hasSave);
    void draw(const Game& game);
    void drawSettings(const Settings& draft, int row, bool changed);   // row 0 to 2 is the selected line, changed shows the not applied note
    void drawPause(const Game& game);

private:
    RenderTexture2D target;   // the 1280 x 720 picture before it is scaled
    Font textFont;    // Geist, status bar, side panel and menus
    Font monoFont;    // Geist Mono, message log and input line
    Font artFont;     // Geist Mono, small, for the ASCII art
    float artCharWidth;

    AsciiConverter converter;
    AsciiArt titleArt;
    AsciiArt logoArt;
    AsciiArt gameOverArt;
    AsciiArt fableArt;
    AsciiArt astraArt;
    AsciiArt actArt[6];   // by act number, 0 is unused
    AsciiArt endingContainedArt;
    AsciiArt endingEscapedArt;

    SinglyLinkedList<std::string> log;   // oldest line first, up to LOG_HISTORY lines
    int logScroll;   // lines the view is scrolled back, 0 shows the newest

    double transitionStart;   // GetTime() when the transition began
    int transitionAct;   // the act shown during the transition, 0 for none

    AsciiArt loadArt(const std::string& fileName, float maxWidth, float maxHeight);
    AsciiArt loadTextArt(const std::string& fileName);
    void drawArt(const AsciiArt& art, float x, float y, float width, float height, Color color);
    void drawText(const std::string& text, float x, float y, Color color);
    std::string fitSidePanel(const std::string& path);
    void drawStatus(const Game& game);
    void drawSidePanel(const Game& game);
    void drawLog();
    void drawInput(const Game& game);
    void drawEnding(const Game& game);
    void drawControls(const std::string& text);
    std::string pauseSaveNote(const Game& game);
    void addLogLine(const std::string& line);
};
