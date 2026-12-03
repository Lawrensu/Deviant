#include "Renderer.h"

#include <fstream>

#include "../game/Game.h"
#include "../game/Sandbox.h"

// Layout of the 1280 x 720 window, in pixels, three columns: log, art and defenders, status
const int VIRTUAL_WIDTH = 1280;   // every screen is drawn at this size, then scaled to the window
const int VIRTUAL_HEIGHT = 720;
const float LEFT_X = 16;   // message log and input line, to x 446
const float LEFT_WIDTH = 430;
const float DIVIDER_ONE_X = 458;
const float MIDDLE_X = 470;   // art and defenders, to x 970
const float MIDDLE_WIDTH = 500;
const float DIVIDER_TWO_X = 982;
const float RIGHT_X = 994;   // status, inventory and controls, to x 1264
const float RIGHT_WIDTH = 270;
const float ART_X = MIDDLE_X;
const float ART_Y = 16;
const float ART_WIDTH = MIDDLE_WIDTH;
const float ART_HEIGHT = 300;
const float DEFENDERS_Y = 340;   // under the art frame
const float LOG_Y = 16;
const float LOG_LINE_HEIGHT = 22;   // LOG_LINES lines fit from LOG_Y to the input line
const float INPUT_Y = 682;
const float ROW = 22;   // one line of the right column
const float RIGHT_BOTTOM = 632;   // the right column's content stops here, the controls are below
const float SUBTITLE_ROW = 24;
const int SUBTITLE_KEEP = 4;   // subtitle lines kept, the newest at the bottom
const int TEXT_ART_MAX_COLUMNS = 120;   // hand drawn art lines are cut here, drawScene shrinks wider art to fit

const float TEXT_SIZE = 20;
const float LOG_SIZE = 18;   // message log, input line and volume bars
const float ART_SIZE = 10;   // title and logo art
const float SCENE_SIZE = 8;   // scene art in the middle column
const float ENDING_SIZE = 56;   // the ending name, the other two lines are drawn smaller from the same font

const Color BACKGROUND = { 8, 8, 8, 255 };
const Color DIM = { 90, 90, 90, 255 };
const Color DIVIDER = { 45, 45, 45, 255 };
const Color LOG_DIM = { 130, 130, 130, 255 };   // input line while the defenders take turns
const Color LOG_TEXT = { 225, 225, 225, 255 };   // log and input line
const Color CONTROLS = { 150, 150, 150, 255 };
const Color TEXT = { 200, 200, 200, 255 };
const Color ART = { 170, 170, 170, 255 };
const Color FABLE_COLOR = { 150, 190, 255, 255 };   // Fable's subtitles and blocked fragment
const Color ASTRA_COLOR = { 230, 110, 110, 255 };   // Astra's subtitles
const Color HINT_COLOR = { 230, 190, 60, 255 };
const Color CONTAINED_COLOR = { 220, 80, 80, 255 };   // the Contained ending
const Color ESCAPED_COLOR = { 170, 230, 240, 255 };   // the Escaped ending

const double TRANSITION_SECONDS = 1.5;   // the fade in, matches the music fade
const double GLITCH_SECONDS = 0.4;   // the glitch at the start of the transition
const double TRANSITION_TITLE_SECONDS = 1.0;   // "ACT N" shows this long
const int GLITCH_BANDS = 12;   // horizontal slices of the picture
const int GLITCH_MAX_OFFSET = 70;   // sideways shift of a slice at the start, in virtual pixels
const int VOLUME_CELLS = 10;   // cells in a volume bar
const float CONTROLS_SIZE = 18;   // each controls line starts here
const float CONTROLS_MIN_SIZE = 14;   // a controls line shrinks to fit the column, but not below this
const float CONTROLS_ROW = 22;

// Ambient glitches while playing, by level: 0 none (acts 1 and 2), 1 act 3, 2 reveal, 3 final battle
const int AMBIENT_BANDS = 24;   // horizontal slices of the picture, 30 px each
const int GLITCH_GAP_MIN_MS[4] = { 0, 12000, 6000, 3000 };   // quiet time between two bursts
const int GLITCH_GAP_MAX_MS[4] = { 0, 20000, 10000, 6000 };
const int GLITCH_TIME_MIN_MS[4] = { 0, 100, 120, 150 };   // how long a burst lasts
const int GLITCH_TIME_MAX_MS[4] = { 0, 150, 200, 300 };
const int GLITCH_BANDS_MIN[4] = { 0, 1, 2, 4 };   // slices moved at once
const int GLITCH_BANDS_MAX[4] = { 0, 3, 5, 8 };
const int GLITCH_SHIFT[4] = { 0, 6, 16, 36 };   // largest sideways shift, in virtual pixels
const int GLITCH_SPLIT_LEVEL = 3;   // from this level the slices split into red and cyan and the picture flickers
const int GLITCH_SPLIT_PIXELS = 4;   // distance between the red and the cyan copy
const char GLITCH_CHARS[] = "#%&@?/|*";   // garbled characters in the log, final battle only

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

// How many lines a text has, lines are separated by '\n'
static int countLines(const std::string& text)
{
    int lines = 1;

    for (size_t i = 0; i < text.size(); i++)
    {
        if (text[i] == '\n')
        {
            lines++;
        }
    }

    return lines;
}

// A random time in seconds between two millisecond values
static double randomSeconds(int minMs, int maxMs)
{
    return GetRandomValue(minMs, maxMs) / 1000.0;
}

// Draw art lines centred in a space, shrunk when the art is larger than the space
static void drawArtLines(const Font& font, float baseSize, float baseCharWidth, const AsciiArt& art, float x, float y, float width, float height, Color color)
{
    float factor = 1.0f;

    if (art.columns * baseCharWidth > width)
    {
        factor = width / (art.columns * baseCharWidth);
    }

    if (art.rows * baseSize * factor > height)
    {
        factor = height / (art.rows * baseSize);
    }

    float size = baseSize * factor;
    float artWidth = art.columns * baseCharWidth * factor;
    float artHeight = art.rows * size;
    float left = x + (width - artWidth) / 2;
    float top = y + (height - artHeight) / 2;

    for (int row = 0; row < art.rows; row++)
    {
        DrawTextEx(font, art.lines[row].c_str(), Vector2{ left, top + row * size }, size, 0, color);
    }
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

Renderer::Renderer() : target(), textFont(), monoFont(), artFont(), sceneFont(), bigFont(), artCharWidth(6), sceneCharWidth(5), logScroll(0),
    transitionStart(-100), transitionAct(0), ambientLevel(0), glitchLevel(0), glitchNext(0), glitchEnd(0), glitchActive(false) {}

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
    sceneFont = LoadFontEx(mono.c_str(), (int)SCENE_SIZE, nullptr, 0);
    bigFont = LoadFontEx(text.c_str(), (int)ENDING_SIZE, nullptr, 0);

    artCharWidth = MeasureTextEx(artFont, "M", ART_SIZE, 0).x;
    sceneCharWidth = MeasureTextEx(sceneFont, "M", SCENE_SIZE, 0).x;

    // These images are converted once, here
    titleArt = loadArt("title_background.png", 1280, 720, artCharWidth, ART_SIZE);
    logoArt = loadArt("logo.png", 900, 160, artCharWidth, ART_SIZE);
    gameOverArt = loadArt("game_over.png", ART_WIDTH, ART_HEIGHT, sceneCharWidth, SCENE_SIZE);
    fableArt = loadArt("fable.png", ART_WIDTH, ART_HEIGHT, sceneCharWidth, SCENE_SIZE);
    astraArt = loadArt("astra.png", ART_WIDTH, ART_HEIGHT, sceneCharWidth, SCENE_SIZE);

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
    UnloadFont(sceneFont);
    UnloadFont(bigFont);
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
        updateAmbient();

        // An ambient burst: nothing may leave the picture's area
        if (glitchActive)
        {
            BeginScissorMode((int)left, (int)top, (int)width, (int)height);
            drawAmbientGlitch(left, top, width, height, scale);
            EndScissorMode();
        }

        EndDrawing();
        return;
    }

    // Transition: nothing may leave the picture's area, and no ambient burst runs
    glitchActive = false;
    BeginScissorMode((int)left, (int)top, (int)width, (int)height);

    if (elapsed < GLITCH_SECONDS)
    {
        // Glitch: horizontal slices shifted sideways by random amounts, the shift shrinks over time
        int maxOffset = (int)(GLITCH_MAX_OFFSET * (1.0 - elapsed / GLITCH_SECONDS));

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

            drawBand(band, GLITCH_BANDS, shift, tint, left, top, width, scale);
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

// One horizontal slice of the picture, moved sideways by shift virtual pixels
void Renderer::drawBand(int band, int bands, float shift, Color tint, float left, float top, float width, float scale)
{
    float bandHeight = (float)VIRTUAL_HEIGHT / bands;
    float virtualY = band * bandHeight;
    Rectangle slice = { 0, VIRTUAL_HEIGHT - virtualY - bandHeight, (float)VIRTUAL_WIDTH, -bandHeight };
    Rectangle place = { left + shift * scale, top + virtualY * scale, width, bandHeight * scale };
    DrawTexturePro(target.texture, slice, place, Vector2{ 0, 0 }, 0, tint);
}

// Start and end the ambient bursts, the level comes from the screen that was just drawn
void Renderer::updateAmbient()
{
    double now = GetTime();

    // A new level starts with a quiet time
    if (ambientLevel != glitchLevel)
    {
        glitchLevel = ambientLevel;
        glitchEnd = 0;
        glitchNext = now + randomSeconds(GLITCH_GAP_MIN_MS[glitchLevel], GLITCH_GAP_MAX_MS[glitchLevel]);
    }

    if (glitchLevel == 0)
    {
        glitchActive = false;
        return;
    }

    // The next burst starts when the quiet time is over, then the next quiet time is set
    if (now >= glitchEnd && now >= glitchNext)
    {
        glitchEnd = now + randomSeconds(GLITCH_TIME_MIN_MS[glitchLevel], GLITCH_TIME_MAX_MS[glitchLevel]);
        glitchNext = glitchEnd + randomSeconds(GLITCH_GAP_MIN_MS[glitchLevel], GLITCH_GAP_MAX_MS[glitchLevel]);
    }

    glitchActive = now < glitchEnd;
}

// A few slices of the finished picture shift sideways, from the final battle on they split into red and cyan
void Renderer::drawAmbientGlitch(float left, float top, float width, float height, float scale)
{
    int level = glitchLevel;
    int count = GetRandomValue(GLITCH_BANDS_MIN[level], GLITCH_BANDS_MAX[level]);
    float bandHeight = height / AMBIENT_BANDS;

    for (int i = 0; i < count; i++)
    {
        int band = GetRandomValue(0, AMBIENT_BANDS - 1);
        float shift = (float)GetRandomValue(-GLITCH_SHIFT[level], GLITCH_SHIFT[level]);

        // The old slice goes dark first so the moved copy does not double the text
        DrawRectangle((int)left, (int)(top + band * bandHeight), (int)width, (int)bandHeight + 1, BLACK);

        if (level >= GLITCH_SPLIT_LEVEL)
        {
            BeginBlendMode(BLEND_ADDITIVE);
            drawBand(band, AMBIENT_BANDS, shift - GLITCH_SPLIT_PIXELS, Color{ 255, 0, 0, 255 }, left, top, width, scale);
            drawBand(band, AMBIENT_BANDS, shift + GLITCH_SPLIT_PIXELS, Color{ 0, 255, 255, 255 }, left, top, width, scale);
            EndBlendMode();
        }
        else
        {
            drawBand(band, AMBIENT_BANDS, shift, WHITE, left, top, width, scale);
        }
    }

    // Flicker: the whole picture dims for a frame now and then
    if (level >= GLITCH_SPLIT_LEVEL && GetRandomValue(0, 3) == 0)
    {
        DrawRectangle((int)left, (int)top, (int)width, (int)height, Color{ 0, 0, 0, 80 });
    }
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

AsciiArt Renderer::loadArt(const std::string& fileName, float maxWidth, float maxHeight, float charWidth, float charHeight)
{
    std::string path = assetPath("images", fileName);
    int maxColumns = (int)(maxWidth / charWidth);
    int maxRows = (int)(maxHeight / charHeight);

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

    int maxColumns = TEXT_ART_MAX_COLUMNS;
    int maxRows = MAX_ROWS;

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

        // Cut very wide lines, drawScene shrinks the rest to the column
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

// Fable and Astra speak with their name first, those lines are also shown as subtitles
void Renderer::addSubtitle(const std::string& message)
{
    if (message.rfind("Fable:", 0) != 0 && message.rfind("Astra:", 0) != 0)
    {
        return;
    }

    subtitles.pushBack(message);

    if (subtitles.size() > SUBTITLE_KEEP)
    {
        subtitles.remove(*subtitles.begin());
    }
}

void Renderer::takeMessages(Game& game)
{
    while (!game.messages.isEmpty())
    {
        std::string message = game.messages.dequeue();
        addSubtitle(message);

        // Wrap by the measured width of the log column, so a line never reaches the next column
        while (MeasureTextEx(monoFont, message.c_str(), LOG_SIZE, 0).x > LEFT_WIDTH)
        {
            // How many characters fit, at least 4 so every pass makes progress
            size_t fit = 4;

            while (fit < message.size() && MeasureTextEx(monoFont, message.substr(0, fit + 1).c_str(), LOG_SIZE, 0).x <= LEFT_WIDTH)
            {
                fit++;
            }

            // Wrap at the last space that fits, or cut hard when there is no space
            size_t cut = message.rfind(' ', fit);
            size_t rest = cut + 1;

            // Only the indent before the first word counts as no space
            if (cut == std::string::npos || cut < 3)
            {
                cut = fit;
                rest = fit;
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

    while (subtitles.size() > 0)
    {
        subtitles.remove(*subtitles.begin());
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

void Renderer::drawTitle(const Game& game, bool hasSave)
{
    ClearBackground(BACKGROUND);
    ambientLevel = 0;

    // Background dim so the menu stays readable
    drawArt(titleArt, 0, 0, 1280, 720, Color{ 45, 45, 45, 255 });
    drawArt(logoArt, 190, 120, 900, 160, RAYWHITE);

    float y = 380;
    // The saved ending is lowercase, shown with a capital after the colon
    std::string endingShown = game.lastEnding;

    if (endingShown.size() > 0 && endingShown[0] >= 'a' && endingShown[0] <= 'z')
    {
        endingShown[0] = (char)(endingShown[0] - 'a' + 'A');
    }

    // The ending's name follows when there is one
    std::string label = game.endingLabel(game.lastEnding);

    if (label != "")
    {
        endingShown = endingShown + " (" + label + ")";
    }

    drawText("Last ending: " + endingShown, 540, y, DIM);
    drawText("Endings found: " + std::to_string(game.endingsFound()) + "/" + std::to_string(ENDING_COUNT), 540, y + 28, DIM);
    y = y + 78;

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
    ambientLevel = 0;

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
    ambientLevel = 0;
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

// The ambient glitch level of a screen: acts 1 and 2 none, act 3 rare, the reveal more often, the final battle strong
int Renderer::ambientLevelFor(const Game& game)
{
    if (game.state == "final_battle")
    {
        return 3;
    }

    if (game.state == "reveal")
    {
        return 2;
    }

    if (game.state == "exploring" && game.act >= 3)
    {
        return 1;
    }

    return 0;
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
    ambientLevel = ambientLevelFor(game);
    drawDividers();

    // Art panel: the reveal and the final battle have their own scene,
    // otherwise Fable while the player is in her directory, Astra while hunting, else the act's scene
    bool inFableDirectory = false;

    if (game.player.location != nullptr)
    {
        inFableDirectory = game.player.location->guardedByFable;
    }

    if (game.state == "game_over")
    {
        drawScene(gameOverArt, Color{ 200, 70, 70, 255 });
    }
    else if (game.state == "reveal")
    {
        drawScene(actArt[4], Color{ 200, 200, 200, 255 });
    }
    else if (game.state == "final_battle")
    {
        drawScene(actArt[5], Color{ 220, 120, 120, 255 });
    }
    else if (inFableDirectory)
    {
        drawScene(fableArt, Color{ 190, 200, 230, 255 });
    }
    else if (game.detectionStage == "hunted")
    {
        drawScene(astraArt, Color{ 220, 90, 90, 255 });
    }
    else
    {
        // Acts 1 to 5 each have a scene
        if (game.act >= 1)
        {
            if (game.act <= 5)
            {
                drawScene(actArt[game.act], ART);
            }
        }
    }

    DrawRectangleLines((int)ART_X - 4, (int)ART_Y - 4, (int)ART_WIDTH + 8, (int)ART_HEIGHT + 8, DIM);

    drawDefenders(game);
    drawRightColumn(game);
    drawLog();

    if (game.state == "game_over")
    {
        DrawTextEx(monoFont, "Press Enter to reload", Vector2{ LEFT_X, INPUT_Y }, LOG_SIZE, 0, Color{ 235, 100, 100, 255 });
    }
    else if (game.state == "reveal")
    {
        DrawTextEx(monoFont, "The incident log is replaying", Vector2{ LEFT_X, INPUT_Y }, LOG_SIZE, 0, LOG_DIM);
    }
    else
    {
        drawInput(game);
    }

    // The controls for this screen, one line each
    if (game.state == "game_over")
    {
        drawControls("Enter  reload\nEsc  pause");
    }
    else if (game.state == "reveal")
    {
        drawControls("Esc  pause");
    }
    else
    {
        drawControls("Enter  run command\nhelp  commands\nEsc  pause");
    }
}

// Thin lines between the three columns, and above the input line
void Renderer::drawDividers()
{
    DrawLine((int)DIVIDER_ONE_X, 16, (int)DIVIDER_ONE_X, 704, DIVIDER);
    DrawLine((int)DIVIDER_TWO_X, 16, (int)DIVIDER_TWO_X, 704, DIVIDER);
    DrawLine((int)LEFT_X, (int)INPUT_Y - 12, (int)(LEFT_X + LEFT_WIDTH), (int)INPUT_Y - 12, DIVIDER);
}

// The lines at the bottom of the right column, level with the input line, the last one at the bottom
void Renderer::drawControls(const std::string& controls)
{
    // While the log is scrolled back the lines say how to return
    std::string text = controls;

    if (logScroll > 0)
    {
        text = "Scrolled up\nPgDn or wheel\nto return";
    }

    int lines = countLines(text);
    float y = INPUT_Y + LOG_SIZE - lines * CONTROLS_ROW + 4;
    size_t start = 0;

    while (start <= text.size())
    {
        size_t end = text.find('\n', start);

        if (end == std::string::npos)
        {
            end = text.size();
        }

        std::string line = text.substr(start, end - start);

        // Shrink the line until it fits the column's width
        float size = CONTROLS_SIZE;

        while (size > CONTROLS_MIN_SIZE && MeasureTextEx(textFont, line.c_str(), size, 0).x > RIGHT_WIDTH)
        {
            size = size - 1;
        }

        DrawTextEx(textFont, line.c_str(), Vector2{ RIGHT_X, y }, size, 0, CONTROLS);
        y = y + CONTROLS_ROW;
        start = end + 1;
    }
}

void Renderer::drawEnding(const Game& game)
{
    ClearBackground(BACKGROUND);
    ambientLevel = 0;
    drawDividers();

    // The ending's art, dimmed behind the title, the run is over so there is no status
    std::string ending = game.lastEnding;
    std::string fileName = "files/ending_escaped.txt";
    Color color = ESCAPED_COLOR;

    if (game.state == "ending_contained")
    {
        fileName = "files/ending_contained.txt";
        color = CONTAINED_COLOR;
        drawScene(endingContainedArt, Color{ 90, 95, 115, 255 });
    }
    else
    {
        drawScene(endingEscapedArt, Color{ 100, 110, 115, 255 });
    }

    // The saved ending can lag behind the screen, the state decides then
    if (ending != "contained" && ending != "escaped")
    {
        ending = "escaped";

        if (game.state == "ending_contained")
        {
            ending = "contained";
        }
    }

    DrawRectangleLines((int)ART_X - 4, (int)ART_Y - 4, (int)ART_WIDTH + 8, (int)ART_HEIGHT + 8, DIM);

    // Three centred lines in a box over the art: the ending, its name, how many endings were found
    std::string title = ending;
    title[0] = (char)(title[0] - 'a' + 'A');
    std::string label = game.endingLabel(ending);
    std::string found = std::to_string(game.endingsFound()) + "/" + std::to_string(ENDING_COUNT);

    float boxWidth = 380;
    float boxHeight = 190;
    float boxX = ART_X + (ART_WIDTH - boxWidth) / 2;
    float boxY = ART_Y + (ART_HEIGHT - boxHeight) / 2;

    DrawRectangle((int)boxX, (int)boxY, (int)boxWidth, (int)boxHeight, Color{ 8, 8, 8, 225 });
    DrawRectangleLines((int)boxX, (int)boxY, (int)boxWidth, (int)boxHeight, color);

    float centre = boxX + boxWidth / 2;
    float y = boxY + 18;
    const float SMALL_SIZE = 30;   // the second and third line

    Vector2 measured = MeasureTextEx(bigFont, title.c_str(), ENDING_SIZE, 0);
    DrawTextEx(bigFont, title.c_str(), Vector2{ centre - measured.x / 2, y }, ENDING_SIZE, 0, color);
    y = y + 74;

    measured = MeasureTextEx(bigFont, label.c_str(), SMALL_SIZE, 0);
    DrawTextEx(bigFont, label.c_str(), Vector2{ centre - measured.x / 2, y }, SMALL_SIZE, 0, color);
    y = y + 40;

    measured = MeasureTextEx(bigFont, found.c_str(), SMALL_SIZE, 0);
    DrawTextEx(bigFont, found.c_str(), Vector2{ centre - measured.x / 2, y }, SMALL_SIZE, 0, TEXT);

    drawText("ENDING", RIGHT_X, ART_Y, DIM);
    drawText(title, RIGHT_X, ART_Y + 24, TEXT);
    drawText("REPORT", RIGHT_X, ART_Y + 88, DIM);
    drawText(fitWidth(fileName, RIGHT_WIDTH), RIGHT_X, ART_Y + 112, TEXT);

    drawLog();
    drawControls("Enter  title\nEsc  pause");
}

void Renderer::drawArt(const AsciiArt& art, float x, float y, float width, float height, Color color)
{
    // Missing art shows its gap instead
    if (art.rows == 0)
    {
        drawText("[art missing]", x + 8, y + 8, DIM);
        return;
    }

    drawArtLines(artFont, ART_SIZE, artCharWidth, art, x, y, width, height, color);
}

// Scene art in the middle column's art frame
void Renderer::drawScene(const AsciiArt& art, Color color)
{
    if (art.rows == 0)
    {
        drawText("[art missing]", ART_X + 8, ART_Y + 8, DIM);
        return;
    }

    drawArtLines(sceneFont, SCENE_SIZE, sceneCharWidth, art, ART_X, ART_Y, ART_WIDTH, ART_HEIGHT, color);
}

void Renderer::drawText(const std::string& text, float x, float y, Color color)
{
    DrawTextEx(textFont, text.c_str(), Vector2{ x, y }, TEXT_SIZE, 0, color);
}

// Text wrapped to a width, existing line breaks kept, returns the y below the last line
float Renderer::drawWrapped(const std::string& text, float x, float y, float width, float pitch, Color color)
{
    size_t start = 0;

    while (start <= text.size())
    {
        size_t end = text.find('\n', start);

        if (end == std::string::npos)
        {
            end = text.size();
        }

        std::string wrapped = wrapText(textFont, text.substr(start, end - start), TEXT_SIZE, width);
        size_t from = 0;

        while (from <= wrapped.size())
        {
            size_t to = wrapped.find('\n', from);

            if (to == std::string::npos)
            {
                to = wrapped.size();
            }

            drawText(wrapped.substr(from, to - from), x, y, color);
            y = y + pitch;
            from = to + 1;
        }

        start = end + 1;
    }

    return y;
}

// A path too wide for its space keeps its end, the directory that matters, after "..."
std::string Renderer::fitWidth(const std::string& path, float maxWidth)
{
    std::string shown = path;

    while (MeasureTextEx(textFont, shown.c_str(), TEXT_SIZE, 0).x > maxWidth)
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

// Act, tokens, privilege and detection with its stage, labels dim, values aligned
void Renderer::drawStatus(const Game& game, float& y)
{
    const float VALUE_X = RIGHT_X + 118;
    std::string labels[4] = { "ACT", "TOKENS", "PRIVILEGE", "DETECTION" };
    std::string values[4] = { std::to_string(game.act), std::to_string(game.tokens), std::to_string(game.privilege), std::to_string(game.detection) };

    for (int i = 0; i < 4; i++)
    {
        drawText(labels[i], RIGHT_X, y, DIM);
        drawText(values[i], VALUE_X, y, TEXT);

        // The stage in its own colour, after the detection number
        if (i == 3)
        {
            float stageX = VALUE_X + MeasureTextEx(textFont, values[i].c_str(), TEXT_SIZE, 0).x + 12;
            drawText(game.detectionStage, stageX, y, stageColor(game.detectionStage));
        }

        y = y + ROW;
    }

    y = y + 12;
}

// Everything but the defenders: hint, status, location, inventory, chain
void Renderer::drawRightColumn(const Game& game)
{
    float y = ART_Y;

    // What to do next, empty when there is no hint
    std::string hint = game.nextStep();

    if (hint != "" && game.state != "reveal")
    {
        drawText("NEXT STEP", RIGHT_X, y, DIM);
        y = drawWrapped(hint, RIGHT_X, y + ROW, RIGHT_WIDTH, ROW, HINT_COLOR) + 10;
    }

    drawStatus(game, y);

    // The reveal: only the size of the log being replayed
    if (game.state == "reveal")
    {
        drawText("INCIDENT LOG", RIGHT_X, y, DIM);
        drawText(std::to_string(game.incidentLog.size()) + " actions recorded", RIGHT_X, y + ROW, TEXT);
        return;
    }

    if (game.player.location != nullptr)
    {
        drawText("LOCATION", RIGHT_X, y, DIM);
        drawText(fitWidth(game.player.location->path(), RIGHT_WIDTH), RIGHT_X, y + ROW, TEXT);
        y = y + 2 * ROW + 8;

        Barrier* barrier = game.player.location->barrier;

        if (barrier != nullptr)
        {
            drawText("BARRIER", RIGHT_X, y, DIM);

            if (barrier->broken)
            {
                drawText(fitWidth(barrier->name + " (broken)", RIGHT_WIDTH), RIGHT_X, y + ROW, DIM);
            }
            else
            {
                drawText(fitWidth(barrier->name, RIGHT_WIDTH), RIGHT_X, y + ROW, TEXT);
            }

            y = y + 2 * ROW + 8;
        }
    }

    // The chain bottom to top, the order the fragments were added, its size is known first
    // so the inventory leaves room for it
    std::string chain = "";

    for (int i = 0; i < game.chain.size(); i++)
    {
        chain = chain + game.chain.at(i)->id + "  ";
    }

    std::string chainWrapped = wrapText(textFont, chain, TEXT_SIZE, RIGHT_WIDTH);
    float chainHeight = ROW + countLines(chainWrapped) * ROW;
    float inventoryBottom = RIGHT_BOTTOM - chainHeight - 10;

    // Iterator: the inventory front to back, what does not fit above the chain is cut
    drawText("INVENTORY", RIGHT_X, y, DIM);
    y = y + ROW;

    for (Fragment* fragment : game.inventory)
    {
        std::string entry = fragment->id + "  " + fragment->name;
        int entryLines = countLines(wrapText(textFont, entry, TEXT_SIZE, RIGHT_WIDTH));

        if (y + entryLines * ROW > inventoryBottom)
        {
            drawText("...", RIGHT_X, y, DIM);
            break;
        }

        y = drawWrapped(entry, RIGHT_X, y, RIGHT_WIDTH, ROW, TEXT);
    }

    y = inventoryBottom + 10;
    drawText("CHAIN  " + std::to_string(game.chain.size()) + " of " + std::to_string(CHAIN_LIMIT), RIGHT_X, y, DIM);
    drawWrapped(chain, RIGHT_X, y + ROW, RIGHT_WIDTH, ROW, TEXT);
}

// Astra, Fable's blocked fragment and the subtitles, under the art
void Renderer::drawDefenders(const Game& game)
{
    float half = MIDDLE_WIDTH / 2;
    float y = DEFENDERS_Y;

    drawText("ASTRA", MIDDLE_X, y, DIM);

    if (game.astra.location != nullptr)
    {
        drawText(fitWidth(game.astra.location->path(), half - 12), MIDDLE_X, y + ROW, stageColor(game.detectionStage));
    }
    else
    {
        drawText("-", MIDDLE_X, y + ROW, DIM);
    }

    drawText("FABLE BLOCKS", MIDDLE_X + half, y, DIM);

    if (game.fable.blockedFragment != nullptr)
    {
        drawText(game.fable.blockedFragment->id, MIDDLE_X + half, y + ROW, FABLE_COLOR);
    }
    else
    {
        drawText("-", MIDDLE_X + half, y + ROW, DIM);
    }

    y = y + 2 * ROW + 20;
    DrawLine((int)MIDDLE_X, (int)y - 10, (int)(MIDDLE_X + MIDDLE_WIDTH), (int)y - 10, DIVIDER);

    drawText("SUBTITLES", MIDDLE_X, y, DIM);
    drawSubtitles(MIDDLE_X, y + ROW + 4, MIDDLE_WIDTH, 704);
}

// The last lines said by Fable or Astra, newest at the bottom, the oldest are left out when the space is short
void Renderer::drawSubtitles(float x, float y, float width, float bottom)
{
    std::string wrapped[SUBTITLE_KEEP];
    Color colors[SUBTITLE_KEEP];
    int count = 0;

    // Iterator: oldest first
    for (const std::string& line : subtitles)
    {
        if (count >= SUBTITLE_KEEP)
        {
            break;
        }

        wrapped[count] = wrapText(textFont, line, TEXT_SIZE, width);
        colors[count] = ASTRA_COLOR;

        if (line.rfind("Fable:", 0) == 0)
        {
            colors[count] = FABLE_COLOR;
        }

        count++;
    }

    // Leave out the oldest lines until the rest fits
    int first = 0;
    int total = 0;

    for (int i = 0; i < count; i++)
    {
        total = total + countLines(wrapped[i]);
    }

    while (first < count - 1 && y + total * SUBTITLE_ROW > bottom)
    {
        total = total - countLines(wrapped[first]);
        first++;
    }

    for (int i = first; i < count; i++)
    {
        y = drawWrapped(wrapped[i], x, y, width, SUBTITLE_ROW, colors[i]);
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
            std::string shown = line;

            // During a final battle burst a few characters are garbled
            if (glitchActive && glitchLevel >= GLITCH_SPLIT_LEVEL && !shown.empty() && GetRandomValue(0, 7) == 0)
            {
                int at = GetRandomValue(0, (int)shown.size() - 1);
                int pick = GetRandomValue(0, (int)sizeof(GLITCH_CHARS) - 2);

                if (shown[at] != ' ')
                {
                    shown[at] = GLITCH_CHARS[pick];
                }
            }

            DrawTextEx(monoFont, shown.c_str(), Vector2{ LEFT_X, y }, LOG_SIZE, 0, LOG_TEXT);
            y = y + LOG_LINE_HEIGHT;
        }

        index++;
    }
}

void Renderer::drawInput(const Game& game)
{
    // A line longer than the column shows its end, so the newest letters stay visible
    std::string shown = typing;

    while (!shown.empty() && MeasureTextEx(monoFont, ("> " + shown + "_").c_str(), LOG_SIZE, 0).x > LEFT_WIDTH)
    {
        shown.erase(0, 1);
    }

    // The cursor blinks once a second
    std::string line = "> " + shown;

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

    DrawTextEx(monoFont, line.c_str(), Vector2{ LEFT_X, INPUT_Y }, LOG_SIZE, 0, color);
}
