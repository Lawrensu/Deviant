#include "Renderer.h"

#include <fstream>

#include "../game/Game.h"
#include "../game/Sandbox.h"

// Layout of the 1280 x 720 window, in pixels
const int VIRTUAL_WIDTH = 1280;   // every screen is drawn at this size, then scaled to the window
const int VIRTUAL_HEIGHT = 720;
const float ART_X = 16;
const float ART_Y = 48;
const float ART_WIDTH = 840;
const float ART_HEIGHT = 420;
const float SIDE_X = 880;
const float SIDE_WIDTH = 384;   // to the window's right edge, less a margin
const float LOG_Y = 482;
const float LOG_LINE_HEIGHT = 22;
const float INPUT_Y = 676;

const float TEXT_SIZE = 20;
const float LOG_SIZE = 18;   // message log, input line and volume bars
const float ART_SIZE = 10;
const int LOG_COLUMNS = 115;   // longer messages wrap onto the next line, 115 x 10.8 px fits ART_X to 1264

const Color BACKGROUND = { 8, 8, 8, 255 };
const Color DIM = { 90, 90, 90, 255 };
const Color LOG_DIM = { 130, 130, 130, 255 };   // input line while the defenders take turns
const Color LOG_TEXT = { 225, 225, 225, 255 };   // log and input line
const Color CONTROLS = { 150, 150, 150, 255 };
const Color TEXT = { 200, 200, 200, 255 };
const Color ART = { 170, 170, 170, 255 };

const double TRANSITION_SECONDS = 1.5;   // the fade in, matches the music fade
const double GLITCH_SECONDS = 0.4;   // the glitch at the start of the transition
const double TRANSITION_TITLE_SECONDS = 1.0;   // "ACT N" shows this long
const int GLITCH_BANDS = 12;   // horizontal slices of the picture
const int GLITCH_MAX_OFFSET = 70;   // sideways shift of a slice at the start, in virtual pixels
const int VOLUME_CELLS = 10;   // cells in a volume bar
const float CONTROLS_SIZE = 18;   // the in-game controls line starts here
const float CONTROLS_MIN_SIZE = 14;   // the in-game controls line shrinks to fit, but not below this

// The full path of a file in the assets folder beside the executable
static std::string assetPath(const std::string& folder, const std::string& fileName)
{
    return Sandbox::gameFolder() + "/assets/" + folder + "/" + fileName;
}

// The colour of each detection stage
static Color stageColor(const std::string& stage)
{
    if (stage == "hunted")
    {
        return Color{ 220, 60, 60, 255 };
    }

    if (stage == "noticed")
    {
        return Color{ 230, 190, 60, 255 };
    }

    return Color{ 90, 200, 120, 255 };
}

// Wrap text at spaces so every line fits maxWidth, lines are separated by '\n'
static std::string wrapText(const Font& font, const std::string& text, float size, float maxWidth)
{
    std::string result = "";
    std::string line = "";
    size_t start = 0;

    while (start <= text.size())
    {
        size_t space = text.find(' ', start);

        if (space == std::string::npos)
        {
            space = text.size();
        }

        std::string word = text.substr(start, space - start);
        std::string attempt = word;

        if (!line.empty())
        {
            attempt = line + " " + word;
        }

        // Start a new line when the word does not fit, a single long word stays as it is
        if (!line.empty() && MeasureTextEx(font, attempt.c_str(), size, 0).x > maxWidth)
        {
            result = result + line + "\n";
            line = word;
        }
        else
        {
            line = attempt;
        }

        start = space + 1;
    }

    return result + line;
}

// A volume as a bar of cells and the number, like [#######   ] 70
static std::string volumeBar(int volume)
{
    int filled = (volume + 5) / 10;

    if (filled < 0)
    {
        filled = 0;
    }

    if (filled > VOLUME_CELLS)
    {
        filled = VOLUME_CELLS;
    }

    std::string bar = "[";

    for (int i = 0; i < VOLUME_CELLS; i++)
    {
        if (i < filled)
        {
            bar = bar + "#";
        }
        else
        {
            bar = bar + " ";
        }
    }

    return bar + "] " + std::to_string(volume);
}

Renderer::Renderer() : target(), textFont(), monoFont(), artFont(), artCharWidth(6), logScroll(0), transitionStart(-100), transitionAct(0) {}

void Renderer::load()
{
    // Everything is drawn here at 1280 x 720, endFrame scales it to the window
    target = LoadRenderTexture(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    // A missing font falls back to raylib's default font
    std::string text = assetPath("fonts", "Geist-Regular.ttf");
    std::string mono = assetPath("fonts", "GeistMono-Regular.ttf");

    textFont = LoadFontEx(text.c_str(), (int)TEXT_SIZE, nullptr, 0);
    monoFont = LoadFontEx(mono.c_str(), (int)LOG_SIZE, nullptr, 0);
    artFont = LoadFontEx(mono.c_str(), (int)ART_SIZE, nullptr, 0);

    artCharWidth = MeasureTextEx(artFont, "M", ART_SIZE, 0).x;

    // These images are converted once, here
    titleArt = loadArt("title_background.png", 1280, 720);
    logoArt = loadArt("logo.png", 900, 160);
    gameOverArt = loadArt("game_over.png", ART_WIDTH, ART_HEIGHT);
    fableArt = loadArt("fable.png", ART_WIDTH, ART_HEIGHT);
    astraArt = loadArt("astra.png", ART_WIDTH, ART_HEIGHT);

    // The act and ending screens are drawn by hand in assets/art
    actArt[1] = loadTextArt("act1_sandbox.txt");
    actArt[2] = loadTextArt("act2_escape.txt");
    actArt[3] = loadTextArt("act3_target.txt");
    actArt[4] = loadTextArt("reveal.txt");
    actArt[5] = loadTextArt("final_battle.txt");
    endingContainedArt = loadTextArt("ending_contained.txt");
    endingEscapedArt = loadTextArt("ending_escaped.txt");
}

void Renderer::unload()
{
    UnloadFont(textFont);
    UnloadFont(monoFont);
    UnloadFont(artFont);
    UnloadRenderTexture(target);
}

void Renderer::beginFrame()
{
    BeginTextureMode(target);
}

void Renderer::endFrame()
{
    EndTextureMode();

    BeginDrawing();
    ClearBackground(BLACK);

    // The largest 16:9 picture that fits the window, centred, black bars on the spare sides
    float scaleX = (float)GetScreenWidth() / VIRTUAL_WIDTH;
    float scaleY = (float)GetScreenHeight() / VIRTUAL_HEIGHT;
    float scale = scaleX;

    if (scaleY < scale)
    {
        scale = scaleY;
    }

    float width = VIRTUAL_WIDTH * scale;
    float height = VIRTUAL_HEIGHT * scale;
    float left = (GetScreenWidth() - width) / 2;
    float top = (GetScreenHeight() - height) / 2;

    // Render textures are upside down, so the source height is negative
    Rectangle source = { 0, 0, (float)VIRTUAL_WIDTH, -(float)VIRTUAL_HEIGHT };
    Rectangle destination = { left, top, width, height };
    double elapsed = GetTime() - transitionStart;

    if (elapsed >= TRANSITION_SECONDS)
    {
        DrawTexturePro(target.texture, source, destination, Vector2{ 0, 0 }, 0, WHITE);
        EndDrawing();
        return;
    }

    // Transition: nothing may leave the picture's area
    BeginScissorMode((int)left, (int)top, (int)width, (int)height);

    if (elapsed < GLITCH_SECONDS)
    {
        // Glitch: horizontal slices shifted sideways by random amounts, the shift shrinks over time
        int maxOffset = (int)(GLITCH_MAX_OFFSET * (1.0 - elapsed / GLITCH_SECONDS));
        float bandHeight = (float)VIRTUAL_HEIGHT / GLITCH_BANDS;

        // Flicker: the whole picture dims now and then
        unsigned char brightness = 255;

        if (GetRandomValue(0, 2) == 0)
        {
            brightness = 120;
        }

        Color tint = { brightness, brightness, brightness, 255 };

        for (int band = 0; band < GLITCH_BANDS; band++)
        {
            float shift = 0;

            // About half of the slices move
            if (GetRandomValue(0, 1) == 0)
            {
                shift = (float)GetRandomValue(-maxOffset, maxOffset);
            }

            float virtualY = band * bandHeight;
            Rectangle slice = { 0, VIRTUAL_HEIGHT - virtualY - bandHeight, (float)VIRTUAL_WIDTH, -bandHeight };
            Rectangle place = { left + shift * scale, top + virtualY * scale, width, bandHeight * scale };
            DrawTexturePro(target.texture, slice, place, Vector2{ 0, 0 }, 0, tint);
        }
    }
    else
    {
        DrawTexturePro(target.texture, source, destination, Vector2{ 0, 0 }, 0, WHITE);
    }

    // Fade in: black over the picture, from opaque to clear
    float fade = 1.0f - (float)(elapsed / TRANSITION_SECONDS);
    DrawRectangleRec(destination, Color{ 0, 0, 0, (unsigned char)(255 * fade) });

    // "ACT N" in the middle, it fades out first
    if (transitionAct > 0 && elapsed < TRANSITION_TITLE_SECONDS)
    {
        std::string title = "ACT " + std::to_string(transitionAct);
        float size = 48 * scale;
        Vector2 measured = MeasureTextEx(textFont, title.c_str(), size, 4);
        float alpha = 1.0f - (float)(elapsed / TRANSITION_TITLE_SECONDS);
        Vector2 position = { left + (width - measured.x) / 2, top + (height - measured.y) / 2 };

        DrawTextEx(textFont, title.c_str(), position, size, 4, Color{ 220, 220, 220, (unsigned char)(255 * alpha) });
    }

    EndScissorMode();
    EndDrawing();
}

void Renderer::scrollLog(int lines)
{
    logScroll = logScroll + lines;

    // The oldest view shows the first LOG_LINES lines
    int most = log.size() - LOG_LINES;

    if (most < 0)
    {
        most = 0;
    }

    if (logScroll > most)
    {
        logScroll = most;
    }

    if (logScroll < 0)
    {
        logScroll = 0;
    }
}

void Renderer::startTransition(int act)
{
    transitionStart = GetTime();
    transitionAct = act;
}

AsciiArt Renderer::loadArt(const std::string& fileName, float maxWidth, float maxHeight)
{
    std::string path = assetPath("images", fileName);
    int maxColumns = (int)(maxWidth / artCharWidth);
    int maxRows = (int)(maxHeight / ART_SIZE);

    if (maxRows > MAX_ROWS)
    {
        maxRows = MAX_ROWS;
    }

    AsciiArt art = converter.convert(path.c_str(), maxColumns);

    // Too tall for the space: convert again with fewer columns so the height fits
    if (art.rows > maxRows)
    {
        int columns = maxColumns * maxRows / art.rows;
        art = converter.convert(path.c_str(), columns);
    }

    return art;
}

AsciiArt Renderer::loadTextArt(const std::string& fileName)
{
    AsciiArt art;
    art.columns = 0;
    art.rows = 0;

    int maxColumns = (int)(ART_WIDTH / artCharWidth);
    int maxRows = (int)(ART_HEIGHT / ART_SIZE);

    if (maxRows > MAX_ROWS)
    {
        maxRows = MAX_ROWS;
    }

    // A missing file leaves rows at 0, so drawArt shows its gap
    std::ifstream file(assetPath("art", fileName));
    std::string line;

    while (art.rows < maxRows && std::getline(file, line))
    {
        // Windows line endings leave a '\r' at the end
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        // A tab has no fixed width in the font
        for (size_t i = 0; i < line.size(); i++)
        {
            if (line[i] == '\t')
            {
                line[i] = ' ';
            }
        }

        // Cut lines that are wider than the panel
        if ((int)line.size() > maxColumns)
        {
            line.resize(maxColumns);
        }

        if ((int)line.size() > art.columns)
        {
            art.columns = (int)line.size();
        }

        art.lines[art.rows] = line;
        art.rows++;
    }

    return art;
}

void Renderer::takeMessages(Game& game)
{
    while (!game.messages.isEmpty())
    {
        std::string message = game.messages.dequeue();

        // Wrap a long message at the last space that fits, or cut it hard when there is no space
        while ((int)message.size() > LOG_COLUMNS)
        {
            size_t cut = message.rfind(' ', LOG_COLUMNS);
            size_t rest = cut + 1;

            if (cut == std::string::npos)
            {
                cut = LOG_COLUMNS;
                rest = LOG_COLUMNS;
            }

            addLogLine(message.substr(0, cut));
            message = "  " + message.substr(rest);
        }

        addLogLine(message);
    }
}

void Renderer::clearLog()
{
    while (log.size() > 0)
    {
        log.remove(*log.begin());
    }

    logScroll = 0;
}

void Renderer::addLogLine(const std::string& line)
{
    log.pushBack(line);

    // A new message brings the view back to the newest lines
    logScroll = 0;

    // Singly linked list: the oldest line is the head, drop it once the history is full
    if (log.size() > LOG_HISTORY)
    {
        log.remove(*log.begin());
    }
}

void Renderer::drawTitle(const std::string& lastEnding, bool hasSave)
{
    ClearBackground(BACKGROUND);

    // Background dim so the menu stays readable
    drawArt(titleArt, 0, 0, 1280, 720, Color{ 45, 45, 45, 255 });
    drawArt(logoArt, 190, 120, 900, 160, RAYWHITE);

    float y = 380;
    // The saved ending is lowercase, shown with a capital after the colon
    std::string endingShown = lastEnding;

    if (endingShown.size() > 0 && endingShown[0] >= 'a' && endingShown[0] <= 'z')
    {
        endingShown[0] = (char)(endingShown[0] - 'a' + 'A');
    }

    drawText("Last ending: " + endingShown, 540, y, DIM);
    y = y + 50;

    if (hasSave)
    {
        drawText("C   Continue", 540, y, TEXT);
        drawText("N   New game", 540, y + 32, TEXT);
        y = y + 64;
    }
    else
    {
        drawText("Enter   New game", 540, y, TEXT);
        y = y + 32;
    }

    drawText("S   Settings", 540, y, TEXT);
    drawText("Esc   Quit", 540, y + 32, DIM);
}

void Renderer::drawSettings(const Settings& draft, int row, bool changed)
{
    ClearBackground(BACKGROUND);

    // Same dimmed title art as the title screen
    drawArt(titleArt, 0, 0, 1280, 720, Color{ 45, 45, 45, 255 });

    float labelX = 340;
    float valueX = 700;
    float y = 200;

    drawText("SETTINGS", labelX, y, RAYWHITE);
    y = y + 80;

    std::string labels[3] = { "Music volume", "Sound effects volume", "Display" };
    std::string values[3] = {
        volumeBar(draft.musicVolume),
        volumeBar(draft.soundVolume),
        "< " + Settings::displayName(draft.displayMode) + " >"
    };

    for (int i = 0; i < 3; i++)
    {
        // The selected row is marked and bright
        Color color = DIM;
        std::string marker = "  ";

        if (i == row)
        {
            color = TEXT;
            marker = "> ";
        }

        drawText(marker + labels[i], labelX - 24, y, color);

        // The bars use the mono font so the cells line up
        if (i < 2)
        {
            DrawTextEx(monoFont, values[i].c_str(), Vector2{ valueX, y + 2 }, LOG_SIZE, 0, color);
        }
        else
        {
            drawText(values[i], valueX, y, color);
        }

        y = y + 48;
    }

    // Warm note while the draft differs from the applied settings
    if (changed)
    {
        drawText("Changes not applied. Enter applies them.", labelX - 24, 540, Color{ 230, 190, 60, 255 });
    }

    drawText("Up Down  select     Left Right  change     Enter  apply     Esc  back", labelX - 24, 600, DIM);
}

std::string Renderer::pauseSaveNote(const Game& game)
{
    std::string act = std::to_string(game.act);

    if (game.state == "reveal")
    {
        return "The reveal is not saved. Continue starts again at the start of Act 3.";
    }

    if (game.state == "game_over")
    {
        return "Your save holds the start of Act " + act + ". Continue starts there.";
    }

    if (game.state == "ending_contained" || game.state == "ending_escaped")
    {
        return "The ending is saved. The next run starts at Act 1.";
    }

    return "Your save holds the start of Act " + act + ". Leaving now loses everything since then.";
}

void Renderer::drawPause(const Game& game)
{
    // The game stays visible underneath, darkened
    draw(game);
    DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Color{ 0, 0, 0, 200 });

    float boxWidth = 560;
    float padding = 40;
    std::string note = wrapText(textFont, pauseSaveNote(game), TEXT_SIZE, boxWidth - 2 * padding);

    // Count the note's lines to size the box
    int noteLines = 1;

    for (size_t i = 0; i < note.size(); i++)
    {
        if (note[i] == '\n')
        {
            noteLines++;
        }
    }

    float boxHeight = (float)(32 + 48 + noteLines * 24 + 32 + 4 * 32 + 24);
    float boxX = (VIRTUAL_WIDTH - boxWidth) / 2;
    float boxY = (VIRTUAL_HEIGHT - boxHeight) / 2;

    DrawRectangle((int)boxX, (int)boxY, (int)boxWidth, (int)boxHeight, BACKGROUND);
    DrawRectangleLines((int)boxX, (int)boxY, (int)boxWidth, (int)boxHeight, DIM);

    float x = boxX + padding;
    float y = boxY + 32;

    drawText("PAUSED", x, y, RAYWHITE);
    y = y + 48;

    // The note, one line at a time
    size_t start = 0;

    while (start <= note.size())
    {
        size_t end = note.find('\n', start);

        if (end == std::string::npos)
        {
            end = note.size();
        }

        drawText(note.substr(start, end - start), x, y, DIM);
        y = y + 24;
        start = end + 1;
    }

    y = y + 32;
    drawText("Esc   Resume", x, y, TEXT);
    drawText("S   Settings", x, y + 32, TEXT);
    drawText("M   Main menu", x, y + 64, TEXT);
    drawText("Q   Quit game", x, y + 96, TEXT);
}

void Renderer::draw(const Game& game)
{
    // The endings have their own screen
    if (game.state == "ending_contained" || game.state == "ending_escaped")
    {
        drawEnding(game);
        return;
    }

    ClearBackground(BACKGROUND);
    drawStatus(game);

    // Art panel: the reveal and the final battle have their own scene,
    // otherwise Fable while the player is in her directory, Astra while hunting, else the act's scene
    bool inFableDirectory = false;

    if (game.player.location != nullptr)
    {
        inFableDirectory = game.player.location->guardedByFable;
    }

    if (game.state == "game_over")
    {
        drawArt(gameOverArt, ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, Color{ 200, 70, 70, 255 });
    }
    else if (game.state == "reveal")
    {
        drawArt(actArt[4], ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, Color{ 200, 200, 200, 255 });
    }
    else if (game.state == "final_battle")
    {
        drawArt(actArt[5], ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, Color{ 220, 120, 120, 255 });
    }
    else if (inFableDirectory)
    {
        drawArt(fableArt, ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, Color{ 190, 200, 230, 255 });
    }
    else if (game.detectionStage == "hunted")
    {
        drawArt(astraArt, ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, Color{ 220, 90, 90, 255 });
    }
    else
    {
        // Acts 1 to 5 each have a scene
        if (game.act >= 1)
        {
            if (game.act <= 5)
            {
                drawArt(actArt[game.act], ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, ART);
            }
        }
    }

    DrawRectangleLines((int)ART_X - 4, (int)ART_Y - 4, (int)ART_WIDTH + 8, (int)ART_HEIGHT + 8, DIM);

    drawSidePanel(game);
    drawLog();

    if (game.state == "game_over")
    {
        DrawTextEx(monoFont, "Press Enter to reload", Vector2{ ART_X, INPUT_Y }, LOG_SIZE, 0, Color{ 235, 100, 100, 255 });
    }
    else if (game.state == "reveal")
    {
        DrawTextEx(monoFont, "The incident log is replaying", Vector2{ ART_X, INPUT_Y }, LOG_SIZE, 0, LOG_DIM);
    }
    else
    {
        drawInput(game);
    }

    // The controls for this screen
    if (game.state == "game_over")
    {
        drawControls("Enter  reload     Esc  pause");
    }
    else if (game.state == "reveal")
    {
        drawControls("Esc  pause");
    }
    else
    {
        drawControls("Enter  run command     help  commands     Esc  pause");
    }
}

// One line at the bottom of the side panel, level with the input line. The side panel
// content ends well above it, and the log ends at LOG_Y + 8 lines = 658, above the input line
void Renderer::drawControls(const std::string& controls)
{
    // While the log is scrolled back the line says how to return
    std::string text = controls;

    if (logScroll > 0)
    {
        text = "Scrolled up  PgDn or wheel to return";
    }

    // Shrink the text until it fits the side panel's width
    float size = CONTROLS_SIZE;

    while (size > CONTROLS_MIN_SIZE && MeasureTextEx(textFont, text.c_str(), size, 0).x > SIDE_WIDTH)
    {
        size = size - 1;
    }

    Vector2 measured = MeasureTextEx(textFont, text.c_str(), size, 0);
    float y = INPUT_Y + (LOG_SIZE - measured.y) / 2;

    DrawTextEx(textFont, text.c_str(), Vector2{ SIDE_X, y }, size, 0, CONTROLS);
}

void Renderer::drawEnding(const Game& game)
{
    ClearBackground(BACKGROUND);

    // The ending's art, the run is over so there is no status bar
    std::string ending = "Escaped";
    std::string fileName = "files/ending_escaped.txt";

    if (game.state == "ending_contained")
    {
        ending = "Contained";
        fileName = "files/ending_contained.txt";
        drawArt(endingContainedArt, ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, Color{ 190, 200, 230, 255 });
    }
    else
    {
        drawArt(endingEscapedArt, ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, RAYWHITE);
    }

    DrawRectangleLines((int)ART_X - 4, (int)ART_Y - 4, (int)ART_WIDTH + 8, (int)ART_HEIGHT + 8, DIM);

    drawText("ENDING", SIDE_X, ART_Y, DIM);
    drawText(ending, SIDE_X, ART_Y + 24, TEXT);
    drawText("REPORT", SIDE_X, ART_Y + 88, DIM);
    drawText(fileName, SIDE_X, ART_Y + 112, TEXT);

    drawLog();
    drawControls("Enter  title     Esc  pause");
}

void Renderer::drawArt(const AsciiArt& art, float x, float y, float width, float height, Color color)
{
    // Missing art shows its gap instead
    if (art.rows == 0)
    {
        drawText("[art missing]", x + 8, y + 8, DIM);
        return;
    }

    // Centre the art in its space
    float artWidth = art.columns * artCharWidth;
    float artHeight = art.rows * ART_SIZE;
    float left = x + (width - artWidth) / 2;
    float top = y + (height - artHeight) / 2;

    for (int row = 0; row < art.rows; row++)
    {
        DrawTextEx(artFont, art.lines[row].c_str(), Vector2{ left, top + row * ART_SIZE }, ART_SIZE, 0, color);
    }
}

void Renderer::drawText(const std::string& text, float x, float y, Color color)
{
    DrawTextEx(textFont, text.c_str(), Vector2{ x, y }, TEXT_SIZE, 0, color);
}

// A path too wide for the side panel keeps its end, the directory that matters, after "..."
std::string Renderer::fitSidePanel(const std::string& path)
{
    std::string shown = path;

    while (MeasureTextEx(textFont, shown.c_str(), TEXT_SIZE, 0).x > SIDE_WIDTH)
    {
        if (shown.size() <= 4)
        {
            return shown;
        }

        // Drop the first character after the "..."
        if (shown.rfind("...", 0) == 0)
        {
            shown = "..." + shown.substr(4);
        }
        else
        {
            shown = "..." + shown.substr(1);
        }
    }

    return shown;
}

void Renderer::drawStatus(const Game& game)
{
    std::string left = "ACT " + std::to_string(game.act) + "     TOKENS " + std::to_string(game.tokens) +
        "     PRIVILEGE " + std::to_string(game.privilege) + "     DETECTION " + std::to_string(game.detection);
    drawText(left, ART_X, 14, TEXT);

    // The stage in its own colour
    float stageX = ART_X + MeasureTextEx(textFont, left.c_str(), TEXT_SIZE, 0).x + 20;
    drawText(game.detectionStage, stageX, 14, stageColor(game.detectionStage));
}

void Renderer::drawSidePanel(const Game& game)
{
    float y = ART_Y;

    // The reveal: only the size of the log being replayed
    if (game.state == "reveal")
    {
        drawText("INCIDENT LOG", SIDE_X, y, DIM);
        drawText(std::to_string(game.incidentLog.size()) + " actions recorded", SIDE_X, y + 24, TEXT);
        return;
    }

    // What to do next, one or two lines, empty when there is no hint
    std::string hint = game.nextStep();

    if (hint != "")
    {
        drawText("NEXT STEP", SIDE_X, y, DIM);
        y = y + 24;

        size_t start = 0;

        while (start <= hint.size())
        {
            size_t end = hint.find('\n', start);

            if (end == std::string::npos)
            {
                end = hint.size();
            }

            drawText(hint.substr(start, end - start), SIDE_X, y, Color{ 230, 190, 60, 255 });
            y = y + 24;
            start = end + 1;
        }

        y = y + 16;
    }

    if (game.player.location != nullptr)
    {
        drawText("LOCATION", SIDE_X, y, DIM);
        drawText(fitSidePanel(game.player.location->path()), SIDE_X, y + 24, TEXT);
        y = y + 64;

        Barrier* barrier = game.player.location->barrier;

        if (barrier != nullptr)
        {
            drawText("BARRIER", SIDE_X, y, DIM);

            if (barrier->broken)
            {
                drawText(barrier->name + " (broken)", SIDE_X, y + 24, DIM);
            }
            else
            {
                drawText(barrier->name, SIDE_X, y + 24, TEXT);
            }

            y = y + 64;
        }
    }

    // Iterator: the inventory front to back
    drawText("INVENTORY", SIDE_X, y, DIM);
    y = y + 24;

    for (Fragment* fragment : game.inventory)
    {
        drawText(fragment->id + "  " + fragment->name, SIDE_X, y, TEXT);
        y = y + 24;
    }

    y = y + 16;

    // The chain bottom to top, the order the fragments were added
    drawText("CHAIN  " + std::to_string(game.chain.size()) + " of " + std::to_string(CHAIN_LIMIT), SIDE_X, y, DIM);
    y = y + 24;
    std::string chain = "";

    for (int i = 0; i < game.chain.size(); i++)
    {
        chain = chain + game.chain.at(i)->id + "  ";
    }

    drawText(chain, SIDE_X, y, TEXT);
    y = y + 40;

    if (game.astra.location != nullptr)
    {
        drawText("ASTRA", SIDE_X, y, DIM);
        drawText(fitSidePanel(game.astra.location->path()), SIDE_X, y + 24, stageColor(game.detectionStage));
        y = y + 64;
    }

    if (game.fable.blockedFragment != nullptr)
    {
        drawText("FABLE BLOCKS", SIDE_X, y, DIM);
        drawText(game.fable.blockedFragment->id, SIDE_X, y + 24, Color{ 190, 200, 230, 255 });
    }
}

void Renderer::drawLog()
{
    float y = LOG_Y;

    // The lines before the visible window are skipped
    int skip = log.size() - LOG_LINES - logScroll;

    if (skip < 0)
    {
        skip = 0;
    }

    int index = 0;

    // Iterator: the log oldest first
    for (const std::string& line : log)
    {
        if (index >= skip && index < skip + LOG_LINES)
        {
            DrawTextEx(monoFont, line.c_str(), Vector2{ ART_X, y }, LOG_SIZE, 0, LOG_TEXT);
            y = y + LOG_LINE_HEIGHT;
        }

        index++;
    }
}

void Renderer::drawInput(const Game& game)
{
    // The cursor blinks once a second
    std::string line = "> " + typing;

    if ((int)(GetTime() * 2) % 2 == 0)
    {
        line = line + "_";
    }

    // Dim while the defenders take their turns
    Color color = LOG_DIM;

    if (!game.turns.isEmpty())
    {
        if (game.turns.front() == &game.player)
        {
            color = LOG_TEXT;
        }
    }

    DrawTextEx(monoFont, line.c_str(), Vector2{ ART_X, INPUT_Y }, LOG_SIZE, 0, color);
}
