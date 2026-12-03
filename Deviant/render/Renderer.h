#pragma once

#include <string>

#include "raylib.h"
#include "AsciiArt.h"
#include "../structures/SinglyLinkedList.h"
#include "../game/Settings.h"

class Game;

const int LOG_LINES = 29;   // message lines shown at a time, the left column from y 16 to y 654 at 22 px a line
const int LOG_HISTORY = 200;   // message lines kept, the player can scroll back through them

// Draws every screen in the raylib window, in three columns: message log and input, art and defenders, status and controls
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

    void drawTitle(const Game& game, bool hasSave);
    void draw(const Game& game);
    void drawSettings(const Settings& draft, int row, bool changed);   // row 0 to 2 is the selected line, changed shows the not applied note
    void drawPause(const Game& game);

private:
    RenderTexture2D target;   // the 1280 x 720 picture before it is scaled
    Font textFont;    // Geist, status bar, side panel and menus
    Font monoFont;    // Geist Mono, message log and input line
    Font artFont;     // Geist Mono, small, for the ASCII art
    Font sceneFont;   // Geist Mono, smaller, for the scene art in the middle column
    Font bigFont;     // Geist, large, for the ending screen
    float artCharWidth;   // title and logo art
    float sceneCharWidth;   // scene art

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
    SinglyLinkedList<std::string> subtitles;   // the last lines said by Fable or Astra, oldest first
    int logScroll;   // lines the view is scrolled back, 0 shows the newest

    double transitionStart;   // GetTime() when the transition began
    int transitionAct;   // the act shown during the transition, 0 for none

    int ambientLevel;   // 0 none, 1 act 3, 2 reveal, 3 final battle, set by every draw, 0 for the menus
    int glitchLevel;   // the level the burst timer was set for
    double glitchNext;   // GetTime() when the next ambient burst may start
    double glitchEnd;   // GetTime() when the running burst ends
    bool glitchActive;   // a burst is running

    AsciiArt loadArt(const std::string& fileName, float maxWidth, float maxHeight, float charWidth, float charHeight);
    AsciiArt loadTextArt(const std::string& fileName);
    void drawArt(const AsciiArt& art, float x, float y, float width, float height, Color color);
    void drawScene(const AsciiArt& art, Color color);
    float drawWrapped(const std::string& text, float x, float y, float width, float pitch, Color color);
    void updateAmbient();
    void drawText(const std::string& text, float x, float y, Color color);
    std::string fitWidth(const std::string& path, float maxWidth);
    int ambientLevelFor(const Game& game);
    void drawBand(int band, int bands, float shift, Color tint, float left, float top, float width, float scale);
    void drawAmbientGlitch(float left, float top, float width, float height, float scale);
    void addSubtitle(const std::string& message);
    void drawSubtitles(float x, float y, float width, float bottom);
    void drawDefenders(const Game& game);
    void drawStatus(const Game& game, float& y);
    void drawRightColumn(const Game& game);
    void drawDividers();
    void drawLog();
    void drawInput(const Game& game);
    void drawEnding(const Game& game);
    void drawControls(const std::string& text);
    std::string pauseSaveNote(const Game& game);
    void addLogLine(const std::string& line);
};
