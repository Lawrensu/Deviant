# Deviant Game Architecture

How the game is built: folders, dependencies, where each assessed concept is used and why, the two design patterns, the classes and the file formats.

Related docs:
- [README](../README.md): The story and gameplay overview
- [Game functionality](game_functionality.md): The use cases and flows implemented here
- [Class diagrams](class_diagram.md): The classes below as Mermaid diagrams


---


# Directory Structure

```text
Deviant/
  Deviant.sln
  Deviant/
    Deviant.vcxproj
    main.cpp              # entry point: the window and its screens, --text for the console game, or --demo <concept>
    demo/
      Demo.h/.cpp         # console demo of each assessed concept, run with --demo <concept>
    structures/
      SinglyLinkedList.h  # inventory
      DoublyLinkedList.h  # action history, incident log
      Stack.h             # fragment chain, tree traversal
      Queue.h             # turn order, messages, sounds
      HashTable.h         # combination lookup, loaded audio
    world/
      World.h/.cpp        # builds each act's directory tree, fragments, barriers and combinations
      Directory.h/.cpp    # tree node, directory tree and its iterator
      Item.h              # fragment, file, barrier
    actors/
      Process.h           # abstract base of every actor
      Player.h/.cpp
      Defender.h/.cpp     # shared defender behaviour
      Fable.h/.cpp
      Astra.h/.cpp
    commands/
      Command.h           # abstract command
      Commands.h/.cpp     # every concrete command
      Parser.h/.cpp       # typed input to command
    game/
      Game.h/.cpp         # state, resources, turn loop, detection, reveal, endings
      Save.h/.cpp         # save file and edit check
      Sandbox.h/.cpp      # files written into the game folder
      Settings.h/.cpp     # volumes and display, saved apart from the run
    render/
      AsciiArt.h/.cpp     # image to ASCII converter, the art both kinds share
      Renderer.h/.cpp     # draws every screen, scaled to the window
    audio/
      Audio.h/.cpp        # music for each screen, sound effects and voice lines
    assets/
      images/             # title, logo, game over, Fable and Astra, converted at start up, and the window icon, used as is
      art/                # hand-drawn ASCII art, read as text
      fonts/              # Geist for text, Geist Mono for ASCII art
      audio/              # bgm/ music, sfx/ effects, fable/ and astra/ voice lines
    vendor/
      raylib/             # prebuilt raylib 5.5 for MSVC, linked from Deviant.vcxproj
  docs/
  notes/
    assets.md             # images, art, fonts and audio, and how they were made
  README.md
```

Runtime folders, beside the executable:
- `assets/`: Copied from `Deviant/assets/` after every build, the game reads its images, fonts and audio from here
- `save/deviant.sav`: The save file
- `save/settings.cfg`: The player's settings, separate from the save
- `files/`: Clue, lore and ending files the player opens from outside the game, listed under File Formats


---


# Dependencies

- raylib: Window, input, font rendering, image loading, and audio for background music and sound effects
	- Vendored in `Deviant/vendor/raylib`, so a fresh clone builds with no extra installs
- C++ standard library: `std::string` for text, `<fstream>` and `<filesystem>` for file operations, `<random>` for Astra
- Windows API: only `GetModuleFileNameA` in `Sandbox.cpp`, to find the folder that holds the executable
- No standard library containers hold game data, every collection is one of the structures below


---


# Assessed Concepts

## Inheritance and Derived Classes

- Application: Every actor that takes a turn (player, Fable, Astra)
- Why: They share a name, a position in the tree and a turn, and defenders share detection and catching on top of that, so the hierarchy is two levels deep
	- `Process` -> `Player`
	- `Process` -> `Defender` -> `Fable`, `Astra`


## Polymorphism

- Application: The turn queue calls `takeTurn` on each actor without knowing which one it is
- Why: The game loop stays the same when an actor is added, each class owns its own behaviour


## Hash Table

- Application: Combination lookup, the key is the chain's fragment ids in order (`f03+f07+f01`) and the value is the barrier it breaks
	- Also the audio files `Audio` loaded, by name, so a queued sound name finds its sound in one lookup
- Why: Every submit is one lookup, average O(1) however many combinations the game holds
- Implementation: Separate chaining, polynomial string hash, 8 buckets at the start, the bucket array doubles when the load factor passes 0.75


## Singly Linked List

- Application: The fragment inventory, in the order fragments were taken, and the renderer's message log
- Why: Fragments are added at the end and removed from anywhere when used, and the inventory is only ever read front to back


## Doubly Linked List

- Application: The action history, one command per node, and the incident log, one action name per node
- Why: Rewind removes from the history's tail and Fable reads it backward from the tail, and the reveal walks the incident log forward from the head, so both directions are used
- Two lists: The history is emptied at every act, since its commands point into that act's world, which is freed when the next act is built
	- The incident log keeps only the names, with their act, so it lasts the whole run and the reveal can replay all of it


## Stack

- Application: The fragment chain being built, and the directory tree traversal
- Why: The player removes only the fragment added last, which is last in first out, the same order the tree traversal visits directories
- Implementation: Fixed capacity array, the chain limit is the capacity


## Queue

- Application: Turn order, the actor at the front takes its turn, then rejoins at the back
	- Also the lines and sounds waiting for the window, and the voice lines waiting in `Audio`, each shown or played in the order it happened
- Why: Turns rotate first in first out, and an actor joins at the back when it becomes active (Astra when Noticed, or from the start of the final battle, where she waits 3 turns before she moves)


## Tree

- Application: The directory tree, each directory knows its parent and children
- Why: Directories nest and never loop, so a tree models them exactly, and the parent link gives the player's way back and Astra's path


## Iterator

- Application: Every structure the game walks: the inventory, the action history (backward), the incident log (forward) and the directory tree (pre order)
- Why: The renderer, Fable and the reveal walk structures without knowing their nodes, and range based for loops work on them


## Command (chosen design pattern)

- Application: Every player action is a command object with `execute` and `undo`
- Why: One pattern gives rewind (undo the tail), the incident log (each command's name) and Fable's rule (read the last add fragment command)
- Alternatives rejected:
	- Memento: Snapshots the whole state every turn, gives rewind but not a log of what the player did
	- Observer: Fits the harness comments, but gives neither rewind nor the log
	- State: Fits the game screens, but the screens are simple enough for a string state


---


# Design Patterns

## Iterator

Roles:
- Aggregate: `SinglyLinkedList`, `DoublyLinkedList`, `DirectoryTree`, each returns iterators through `begin()` and `end()`
- Iterator: A nested `Iterator` class per structure, holding the current position and nothing else
- Client: `Renderer` (inventory, message log), `Parser` (inventory view), `Fable` (history backward), `Game` at the reveal (incident log forward, one entry per update, the iterator kept in `revealAt`), `DirectoryTree::find` (tree search), `Save` (the file holding a fragment), `World` (Fable guards every final battle directory)

Each iterator offers the same operations, so every client walks every structure the same way:
- `operator*`: The current value
- `operator++`: The next value
- `operator--`: The previous value, doubly linked list only
- `operator!=`: Compared against `end()` to stop

Per structure:
- Singly linked list: Holds a node pointer, `++` follows `next`
- Doubly linked list: Holds a node pointer, `++` follows `next`, `--` follows `prev`, and `last()` starts a backward walk at the tail
- Directory tree: Pre order, holds a `Stack` of directories still to visit, `++` pops one and pushes its children in reverse so the first child is visited first

```cpp
// Inside SinglyLinkedList<T>, DoublyLinkedList<T> is the same with operator--
class Iterator {
public:
    T& operator*() const;
    Iterator& operator++();
    bool operator!=(const Iterator& other) const;
private:
    Node* current;   // nullptr is end()
};

// Inside DirectoryTree
class PreorderIterator {
public:
    Directory* operator*() const;
    PreorderIterator& operator++();
    bool operator!=(const PreorderIterator& other) const;
private:
    Stack<Directory*, TREE_STACK_LIMIT> toVisit;   // empty is end()
};
```


## Command

Roles:
- Command: The abstract `Command`, declares `execute`, `undo`, `canUndo`, `name` and `tokenCost`
- Concrete commands: `MoveCommand`, `OpenFileCommand`, `UnlockCommand`, `AddFragmentCommand`, `RemoveFragmentCommand`, `SubmitChainCommand`, each stores what it needs to undo itself
- Client: `Parser`, turns typed input into a concrete command
- Invoker: `Game::perform` and `Game::rewind`
- Receiver: `Game` and its parts (location, inventory, chain, resources), which the commands change
- History: `DoublyLinkedList<Command*>`, owned by `Game`

Flow of one action:
1. The player types a command, `Parser` checks every rule and builds the concrete command, so a refused action costs nothing
2. `Game::perform` checks the tokens, charges them and calls `execute`
3. The command is pushed to the back of the history, and its `name`, with the act, to the back of the incident log
4. Fable reads the history backward for the last `AddFragmentCommand` to block

Flow of a rewind:
1. `Game::rewind` reads the back of the history
2. If `canUndo` is false (a submitted chain): Refuse
3. Else: Pop it, call `undo`, then charge tokens and raise detection
4. The incident log gains a `rewind` entry, the undone action stays in it

Flow of the reveal:
- Walk the incident log from the head and show each entry, oldest first, one per update, with Fable's and Astra's lines before and after

What each command stores to undo itself:
- `MoveCommand`: The directory it left
- `OpenFileCommand`: The file, and the fragment it took, if any
- `UnlockCommand`: The directory or file it unlocked and the privilege spent
- `AddFragmentCommand`: The fragment, which `undo` pops off the chain and returns to the inventory
- `RemoveFragmentCommand`: The fragment, which `undo` pushes back onto the chain
- `SubmitChainCommand`: Nothing, it cannot be undone, it keeps the chain key and the result only for the incident log


---


# Classes

## `structures/`

```cpp
// Singly linked list, the inventory
template <typename T>
class SinglyLinkedList {
public:
    void pushBack(const T& value);      // O(1), keeps a tail pointer
    bool remove(const T& value);        // first match, true when found
    bool contains(const T& value) const;
    int size() const;
    Iterator begin() const;             // forward iterator
    Iterator end() const;
private:
    struct Node { T value; Node* next; };
    Node* head;
    Node* tail;
    int count;
};

// Doubly linked list, the action history
template <typename T>
class DoublyLinkedList {
public:
    void pushBack(const T& value);
    T popBack();                        // rewind
    const T& back() const;
    int size() const;
    Iterator begin() const;             // ++ forward, -- backward
    Iterator end() const;
    Iterator last() const;              // at the tail, where a backward walk starts
private:
    struct Node { T value; Node* prev; Node* next; };
    Node* head;
    Node* tail;
    int count;
};

// Fixed capacity stack, the chain and the tree traversal
template <typename T, int Capacity>
class Stack {
public:
    bool push(const T& value);          // false when full
    T pop();
    const T& top() const;
    const T& at(int index) const;       // bottom is 0, to build the combination key
    bool isEmpty() const;
    bool isFull() const;
    int size() const;
private:
    T items[Capacity];
    int count;
};

// Linked queue, the turn order
template <typename T>
class Queue {
public:
    void enqueue(const T& value);
    T dequeue();
    const T& front() const;
    bool isEmpty() const;
    int size() const;
private:
    struct Node { T value; Node* next; };
    Node* head;
    Node* tail;
    int count;
};

// String keyed hash table, the combination lookup
template <typename V>
class HashTable {
public:
    void insert(const std::string& key, const V& value);
    V* find(const std::string& key);    // nullptr when missing
    bool remove(const std::string& key);
    void clear();                       // frees every entry, used when the next act is built
    double loadFactor() const;
    void print() const;                 // demo only, every bucket and its chain
private:
    struct Entry { std::string key; V value; Entry* next; };
    Entry** buckets;
    int bucketCount;
    int count;
    int hash(const std::string& key) const;  // polynomial, base 31
    void rehash();                            // doubles the buckets
};
```


## `world/`

```cpp
struct Fragment { std::string id; std::string name; std::string description; };

struct File {
    std::string name;
    std::string text;
    Fragment* fragment;      // nullptr when the file holds none
    bool locked;
    int unlockCost;          // privilege
};

struct Barrier {
    std::string id;
    std::string name;
    bool broken;
    int privilegeReward;
};

class Directory {
public:
    std::string name;
    Directory* parent;
    Directory* children[MAX_CHILDREN];
    int childCount;
    File* files[MAX_FILES];
    int fileCount;
    Barrier* barrier;        // nullptr when the directory has none
    bool locked;
    int unlockCost;
    bool guardedByFable;
    std::string path() const;
};

class DirectoryTree {
public:
    Directory* root;
    Directory* find(const std::string& path) const;
    Directory* nextStepToward(Directory* from, Directory* to) const;  // Astra's path through the parent links
    PreorderIterator begin() const;   // uses Stack
    PreorderIterator end() const;
};

class World {
public:
    DirectoryTree tree;
    HashTable<Barrier*> combinations;
    SinglyLinkedList<Fragment*> fragments;  // owns every fragment of the act, wherever it is now
    SinglyLinkedList<Barrier*> barriers;    // owns every barrier of the act
    Directory* astraStart;                  // where Astra appears when she becomes active
    int tokenGrant;                         // tokens the harness adds when the act starts
    std::string outsideFileName;            // a file the act writes into files/, empty when none
    std::string outsideFileText;
    void buildAct(int act);  // directories, files, fragments, barriers and combinations of one act
private:
    void clear();            // frees the last act before the next is built
    void buildAct1();        // one builder per act with a world
    void buildAct2();
    void buildAct3();
    void buildAct5();
};
```

Acts:
- 1 to 3: Explored worlds, Fable guards some directories from Act 2
- 4: The reveal, no world, `buildAct(4)` leaves the tree empty
- 5: The final battle world, Fable guards every directory and Sol.exe starts with every fragment in its inventory


## `actors/`

```cpp
class Process {
public:
    std::string name;
    Directory* location;
    virtual bool takeTurn(Game& game) = 0;  // true when the turn is done
    virtual ~Process();
};

class Player : public Process {
public:
    bool takeTurn(Game& game) override;     // done once the typed command has run
};

class Defender : public Process {
public:
    bool catches(const Player& player) const;  // same directory
};

// Fable never moves, her location stays nullptr, in the final battle she guards every directory
class Fable : public Defender {
public:
    bool takeTurn(Game& game) override;     // raises detection on entry, blocks the last added fragment while the player is in her directory
    Fragment* blockedFragment;
private:
    Directory* watching;                    // her directory the player was in last turn, to tell entering from staying
};

class Astra : public Defender {
public:
    bool takeTurn(Game& game) override;     // idle, patrol or hunt by detection stage
    double wrongBranchChance;               // 0.25, Game sets 0.5 in the final battle only
    int waitTurns;                          // hunting turns she still skips before she moves, Game sets 3 in the final battle
private:
    std::mt19937 random;                    // <random>
    Directory* randomNeighbour(Directory* from, Directory* avoid);  // parent or a child, for patrols and wrong branches
};
```


## `commands/`

```cpp
class Command {
public:
    virtual void execute(Game& game) = 0;
    virtual void undo(Game& game) = 0;
    virtual bool canUndo() const;           // false for SubmitChain
    virtual std::string name() const = 0;   // shown in the incident log
    virtual int tokenCost() const = 0;
    virtual ~Command();
};

// Commands.h: MoveCommand, OpenFileCommand, UnlockCommand, AddFragmentCommand,
// RemoveFragmentCommand, SubmitChainCommand, each overrides the methods above
// AddFragmentCommand also has getFragment(), which Fable reads

class Parser {
public:
    // nullptr when the input is not a command: a view (ls, inventory, chain, status, help),
    // a mistake or a refused action, the output or the reason goes to Game::messages
    Command* parse(const std::string& input, Game& game);
private:
    // one parse function per command and one show function per view
};
```

Parser details:
- A trailing `/` on a typed name is dropped, so `cd cache/` works as `ls` shows it
- `ls` calls `Game::showDirectory`, and so does `MoveCommand::execute`, so every move ends with the listing
- `open` with a name that is a directory here says to use `cd`, and a file inside a child directory says which one to `cd` into


## `game/`

```cpp
class Game {
public:
    std::string state;   // "title", "exploring", "reveal", "final_battle", "game_over", "ending_contained", "ending_escaped"
    int act;
    int tokens;
    int privilege;
    int detection;
    std::string detectionStage;  // "hidden", "noticed", "hunted"

    World world;
    Player player;
    Fable fable;
    Astra astra;

    SinglyLinkedList<Fragment*> inventory;
    Stack<Fragment*, CHAIN_LIMIT> chain;
    DoublyLinkedList<Command*> history;           // the act's commands, for rewind and Fable
    DoublyLinkedList<std::string> incidentLog;    // every action of the run, replayed at the reveal
    Queue<Process*> turns;
    Queue<std::string> messages;     // lines waiting to be shown to the player
    Queue<std::string> sounds;       // sound and voice names waiting, only the window plays them
    std::string input;               // the line the player typed, empty while waiting

    Save save;
    Sandbox sandbox;
    int reloadCount;                 // reloads after a game over, across every run
    std::string lastEnding;          // "none", "contained" or "escaped"
    bool foundContained;             // the Contained ending was reached in any run, kept in the save
    bool foundEscaped;               // the Escaped ending was reached in any run, kept in the save

    void newGame();                  // Act 1 with the starting resources, then save
    bool continueGame();             // load the save, false when there is none, an edited save starts at hunted
    void reload();                   // after a game over: load, count the reload, comment, save
    bool perform(Command* command);  // charge, execute, record, false when refused
    bool rewind();                   // false when refused
    void raiseDetection(int amount); // tells the player when the stage changes, Astra joins the turns when noticed
    void update();                   // one frame: the front actor takes its turn, or the reveal's next line
    void startAct(int act);          // also empties the inventory and chain, adds the act's tokens and writes its file
    void say(const std::string& text);
    void showDirectory();            // the path, barrier, child directories and files, then a "Try:" line, what ls shows and every move ends with
    int endingsFound() const;        // how many different endings were ever reached, 0 to ENDING_COUNT (2)
    std::string endingLabel(const std::string& ending) const;  // "Bad Ending" for contained, "True Ending" for escaped, "" otherwise
    std::string nextStep() const;    // a hint of up to 2 lines for NEXT STEP in the right column, empty when there is none
private:
    DoublyLinkedList<std::string>::Iterator revealAt;  // the next incident log entry the reveal shows
    int revealStep;
    void writeSave();                // tells the player when the save cannot be written
    void clearHistory();
    void suggestMoves();             // the "Try:" line, from the real names in the directory
    bool actComplete();              // every barrier of the act is broken
    void gameOver(const std::string& reason);
    void startReveal();              // after Act 3
    void showRevealLine();           // the last line starts the final battle and saves
    void endRun(const std::string& ending, const std::string& reason);  // ending file, the save becomes the next run
};

class Save {
public:
    bool load(Game& game);           // false when there is no save, starts the saved act, an edited save still loads, an act with no world falls back to Act 1
    bool write(const Game& game);    // false when the file is locked or read only
    bool wasEdited() const;          // checksum mismatch, or a value that cannot be read
private:
    bool edited;
    static std::string path();       // save/deviant.sav in the game folder
    static int checksum(const std::string& text);
};

class Sandbox {
public:
    static std::string gameFolder(); // the folder that holds Deviant.exe
    bool writeFile(const std::string& name, const std::string& text);  // only inside files/, false when it cannot be written
};

// Player settings, apart from the save: they belong to the player, not the run
const int DISPLAY_MODES = 4;       // 0: 1280 x 720, 1: 1600 x 900, 2: 1920 x 1080 (all windowed), 3: fullscreen
const int VOLUME_STEP = 10;

class Settings {
public:
    int musicVolume;               // 0 to 100
    int soundVolume;               // 0 to 100, sound effects and voice lines
    int displayMode;               // 0 to DISPLAY_MODES - 1
    Settings();                    // defaults: music 70, sound 80, display 0
    bool load();                   // save/settings.cfg, false when missing, unknown keys ignored, a bad or out of range value keeps the default
    bool write();                  // creates save/ if needed, false when it cannot write
    static std::string displayName(int mode);   // "Windowed 1280 x 720", "Windowed 1600 x 900", "Windowed 1920 x 1080", "Fullscreen"
    static int displayWidth(int mode);          // 1280, 1600, 1920, 0 for fullscreen
    static int displayHeight(int mode);         // 720, 900, 1080, 0 for fullscreen
private:
    std::string path();            // save/settings.cfg in the game folder
};
```

- `Game` knows nothing of `Settings`, pause or the screens, they live in `main.cpp`, `Renderer` and `Audio`


## `render/`

```cpp
struct AsciiArt {
    int columns;
    int rows;
    std::string lines[MAX_ROWS];
};

class AsciiConverter {
public:
    AsciiArt convert(const char* imagePath, int columns);  // raylib loads the image, each cell's mean brightness picks a character
private:
    std::string ramp;  // characters from dark to light, " .:-=+*#%@"
};
// A cell is taller than wide (Geist Mono is about 0.6 as wide as tall), so the art keeps its shape

class Renderer {
public:
    std::string typing;                          // the line being typed, moved to Game::input on Enter
    void load();                                 // fonts and art after the window opens, every image converted once, every text art read once
    void unload();
    void takeMessages(Game& game);               // new lines from Game::messages into the log, wrapped by measured pixel width, Fable and Astra lines also become subtitles
    void clearLog();                             // when a run starts from the title
    void scrollLog(int lines);                   // positive goes back to older lines, clamped to the history
    void startTransition(int act);               // fade in from black with a glitch, act 0 shows no title
    void beginFrame();                           // start drawing into the 1280 x 720 render texture
    void endFrame();                             // scale the texture to the window and show it, with the transition on top
    void drawTitle(const Game& game, bool hasSave);  // the last ending with its name, endings found, then the menu
    void draw(const Game& game);                 // three columns: log and input, scene art with defenders and subtitles, status and controls, or the ending screen
    void drawSettings(const Settings& draft, int row, bool changed);  // the three rows of the draft, row is the selected one, changed shows the not applied note
    void drawPause(const Game& game);            // the game darkened, a box with the save note and the options
private:
    RenderTexture2D target;                      // the 1280 x 720 picture before it is scaled
    Font textFont, monoFont, artFont;            // Geist, Geist Mono, Geist Mono small for the title and logo art
    Font sceneFont, bigFont;                     // Geist Mono smaller for the scene art, Geist large for the ending screen
    float artCharWidth, sceneCharWidth;          // measured width of one character of artFont and sceneFont
    AsciiConverter converter;
    AsciiArt titleArt, logoArt, gameOverArt, fableArt, astraArt, actArt[6], endingContainedArt, endingEscapedArt;
    SinglyLinkedList<std::string> log;           // the last LOG_HISTORY (200) messages, the oldest drops from the head
    SinglyLinkedList<std::string> subtitles;     // the last 4 lines said by Fable or Astra, oldest first
    int logScroll;                               // lines scrolled back, 0 is the newest, reset by a new line and clearLog
    double transitionStart;                      // GetTime() when the transition began
    int transitionAct;                           // the act named in the transition
    int ambientLevel;                            // 0 none, 1 Act 3, 2 reveal, 3 final battle, set by every draw, 0 for the menus
    int glitchLevel;                             // the level the burst timer was set for
    double glitchNext, glitchEnd;                // GetTime() when the next burst may start, when the running burst ends
    bool glitchActive;                           // a burst is running
    std::string fitWidth(const std::string& path, float maxWidth);  // a long path keeps its end after "..."
    AsciiArt loadArt(const std::string& fileName, float maxWidth, float maxHeight, float charWidth, float charHeight);  // an image from assets/images, converted to fit the space
    AsciiArt loadTextArt(const std::string& fileName);  // a text file from assets/art, lines cut at 120 columns, drawScene shrinks it to the art frame
    void drawScene(const AsciiArt& art, Color color);   // the scene art in the middle column's art frame
    float drawWrapped(const std::string& text, float x, float y, float width, float pitch, Color color);  // wraps to a width, returns the y below the last line
    int ambientLevelFor(const Game& game);       // the glitch level of a screen
    void updateAmbient();                        // starts and ends the ambient bursts
    void drawAmbientGlitch(float left, float top, float width, float height, float scale);  // slices of the finished picture shift sideways
    void drawBand(int band, int bands, float shift, Color tint, float left, float top, float width, float scale);  // one slice of the picture
    void addSubtitle(const std::string& message);       // keeps a line that starts with "Fable:" or "Astra:"
    void drawSubtitles(float x, float y, float width, float bottom);  // the last lines, Fable blue and Astra red, the oldest left out when the space is short
    void drawDefenders(const Game& game);        // Astra's location, Fable's blocked fragment, then the subtitles, under the art
    void drawStatus(const Game& game, float& y); // act, tokens, privilege and detection with its stage
    void drawRightColumn(const Game& game);      // NEXT STEP, status, location, barrier, inventory, chain
    void drawDividers();                         // lines between the three columns and above the input line
    void drawLog();                              // LOG_LINES lines of the log
    void drawInput(const Game& game);            // the typed line at the bottom of the left column
    void drawEnding(const Game& game);           // the ending screen
    void drawControls(const std::string& text);  // the controls, one line each, the last at the bottom of the right column, shrinks to fit the column
    std::string pauseSaveNote(const Game& game); // what the save holds, by the game's state
};
```

Where the art comes from:
- Converted from images: The title background, the logo, game over, Fable and Astra
- Drawn by hand as text: Acts 1 to 3, the reveal, the final battle and both endings
- Both end as the same `AsciiArt`, drawn centred in their space: `drawArt` for the title and logo, `drawScene` for the scene art in the middle column
- The art frame is 500 x 300 pixels, converted images are fitted to it, a hand drawn line is cut at 120 columns and at most 80 rows are read, `drawScene` shrinks wider or taller art to fit

Layout of the game screen, in the 1280 x 720 space, three columns with thin dividers:
- Left, x 16 to 446, full height: `drawLog` shows `LOG_LINES` (29) lines at 22 pixels a line, `drawInput` is the line at the bottom, a line longer than the column shows its end
	- Messages wrap by their measured pixel width in `takeMessages`, a wrapped line continues with a two space indent
- Middle, x 470 to 970: The scene art in its frame on top, then `drawDefenders` below
	- ASTRA: Her location, coloured by the detection stage, or "-" when she is not placed
	- FABLE BLOCKS: The id of the fragment Fable blocks, or "-"
	- SUBTITLES: The last 4 lines said by Fable or Astra (`SUBTITLE_KEEP`), Fable blue and Astra red, the oldest are left out when the space is short, the lines also stay in the log
- Right, x 994 to 1264: `drawRightColumn` draws NEXT STEP (not in the reveal), status, location, barrier, inventory and chain, the controls end the column at the bottom
	- The inventory is cut with "..." when it does not fit above the chain

Screens drawn by `draw`, picked by `Game::state`:
- Game over: The game over art
- Exploring: Fable while the player is in her directory, else Astra while hunted, else the act's art
- Reveal: The reveal art, the right column shows how many actions the incident log holds
- Final battle: The final battle art
- Ending: The ending's art in the middle column with a box over it holding the ending name, its label and N/2, the right column shows the ending and the report file's name, the log stays on the left, no status

Scaling:
- Every screen is drawn at 1280 x 720 into the render texture `target`, so the layout is the same at every window size
- `beginFrame` starts drawing into `target`, `endFrame` draws it to the window
	- The scale is the smaller of window width / 1280 and window height / 720, so the picture is the largest 16:9 one that fits
	- The picture is centred on a black background, the spare sides are black bars
	- The texture is drawn flipped, since render textures are upside down, and filtered bilinearly

Log scrolling:
- The log keeps `LOG_HISTORY` lines, `drawLog` shows `LOG_LINES` (29) of them
- `drawLog` skips the first size - LOG_LINES - logScroll lines with the iterator, then draws the next `LOG_LINES`
- `main.cpp` reads the wheel (3 lines a notch) and PgUp, PgDn (`LOG_LINES`, 29 lines) on the game screen and calls `scrollLog`
- While `logScroll` is above 0, `drawControls` shows "Scrolled up  PgDn or wheel to return"

Transition:
- `startTransition` stores `GetTime()`, `main.cpp` calls it when a run starts from the title and when `game.act` changes during play (tracked in `shownAct`)
- In `endFrame`, for `TRANSITION_SECONDS` (1.5) after the start, a black rectangle over the picture goes from opaque to clear
- For the first `GLITCH_SECONDS` (0.4) the picture is drawn in 12 horizontal slices, each moved by a random sideways amount that shrinks to 0, with random flicker dimming
- "ACT N" is drawn in the middle for the first second, fading out
- Input is never blocked, the scissor keeps the glitch inside the scaled picture

Ambient glitches:
- `draw` sets `ambientLevel` from `ambientLevelFor`: 0 for Acts 1 and 2, game over and the endings, 1 for exploring in Act 3, 2 for the reveal, 3 for the final battle, the menus and the pause set 0
- `endFrame` calls `updateAmbient` only after the transition ends, so no burst runs during it
- A new level starts with a quiet time, then bursts alternate with quiet times, set by the constants at the top of `Renderer.cpp`, indexed by level (1, 2, 3):
	- Quiet time between bursts: 12 to 20 seconds, 6 to 10 seconds, 3 to 6 seconds
	- Burst length: 100 to 150 ms, 120 to 200 ms, 150 to 300 ms
	- Slices moved at once, of the 24 slices of 30 pixels: 1 to 3, 2 to 5, 4 to 8
	- Largest sideways shift: 6, 16 and 36 pixels
- `drawAmbientGlitch` blacks out each chosen slice and draws it shifted, from level 3 (`GLITCH_SPLIT_LEVEL`) the slice is drawn twice additively, red and cyan, 4 pixels either side of the shift, and the whole picture dims for a frame one time in four
- At level 3 `drawLog` also swaps a few characters of a line for one of `#%&@?/|*` during a burst

Screens drawn by `Renderer`, picked by `main.cpp`:
- Settings (`drawSettings`): The dimmed title art, then Music volume and Sound effects volume as a bar of cells, and Display as `< name >`, the selected row is marked and bright, a yellow "Changes not applied. Enter applies them." line shows when `changed` is true
- Pause (`drawPause`): `draw` for the game underneath, a dark overlay, then a box with PAUSED, the note from `pauseSaveNote` and the four options
- `pauseSaveNote` text by state:
	- Reveal: "The reveal is not saved. Continue starts again at the start of Act 3."
	- Game over: "Your save holds the start of Act N. Continue starts there."
	- Either ending: "The ending is saved. The next run starts at Act 1."
	- Otherwise: "Your save holds the start of Act N. Leaving now loses everything since then."
- Controls on every screen, `drawControls` for the in-game ones, the others draw their own lines:
	- Title: C Continue and N New game with a save, else Enter New game, then S Settings and Esc Quit
	- Exploring and final battle: Enter run command, help commands, Esc pause
	- Game over: Enter reload, Esc pause
	- Reveal: Esc pause
	- Ending: Enter title, Esc pause
	- Settings: Up Down select, Left Right change, Enter apply, Esc back
	- Pause: Esc Resume, S Settings, M Main menu, Q Quit game


## `audio/`

```cpp
class Audio {
public:
    void load();                     // after the window opens, every file in assets/audio that exists
    void unload();
    void playMusic(const std::string& name);  // only asks for a track, update fades to it, a missing name fades to silence
    void takeSounds(Game& game);     // Game::sounds: effects play now, voice lines wait in voices
    void update();                   // once a frame: fade and feed the music, start the next voice line when the last ends
    void setVolumes(int music, int sound);  // the settings, 0 to 100 each, set at start up and after every change
    bool voiceBusy();                // a voice line is playing or waiting, the reveal waits for it
private:
    HashTable<Sound> sounds;         // file name to loaded effect or voice line
    HashTable<Music> music;          // file name to music stream
    std::string currentMusic;        // the track playing now
    std::string nextMusic;           // the track asked for
    float musicVolume;               // 0 to 1, the fade
    float musicLevel;                // 0 to 1, the music setting, scales the fade
    float soundLevel;                // 0 to 1, the sound setting, for effects and voice lines
    Queue<std::string> voices;       // voice lines waiting, so two never overlap
    std::string playingVoice;
};
```

- Game logic never calls raylib, it only queues names in `Game::sounds`, so text mode and the demos stay silent
- `sfx_key` is queued by `main.cpp` for each typed character, it is one short keystroke (about 105 ms), and `sfx_move` is cut to start at the door sound
- `main.cpp` picks the music for each screen: title, Act 1 to 3, reveal, final battle, ending
- Volumes: `setVolumes` turns the settings into `musicLevel` and `soundLevel`, the music plays at the fade times `musicLevel`, effects and voice lines at `soundLevel`
- Fades: A new track fades the old one out over 1.5 seconds, then fades in over 1.5 seconds, the first track only fades in
- Each file sits in the subfolder its name starts with: `music_` in `bgm/`, `sfx_` in `sfx/`, `fable_` in `fable/`, `astra_` in `astra/`


## `main.cpp`

The window game (`runWindowGame`) is a loop over four screens held in one string, `Game::state` only matters on `"game"`:
- `"title"`: C continue, N new game (Enter when there is no save), S opens the settings, Esc quits
- `"game"`: The run, drawn by `Renderer::draw`, Esc switches to `"paused"` and keeps the typed line
- `"paused"`: Turns, Astra and the reveal do not run, the music keeps playing
	- Esc resumes, the reveal's next line waits a full line (0.4 seconds)
	- S opens the settings, M goes to the title after reading the save again, Q quits
- `"settings"`: `settingsBack` holds the screen it returns to, `settingsRow` the selected row, Esc goes back
	- Opening the settings copies `settings` into `draft`, the screen edits and draws `draft`

Setup and helpers:
- `SetExitKey(KEY_NULL)`: Esc no longer closes the window, the close button, Q in the pause menu and Esc on the title end the loop
- At start up: `Settings::load`, `applyDisplay`, then `Audio::setVolumes` after the audio loads
- `applyDisplay`: Fullscreen sizes the window to the monitor and toggles fullscreen, a windowed mode leaves fullscreen, sets the size and centres the window
- `updateSettings`: Up and Down move the row, Left and Right step a volume of `draft` by `VOLUME_STEP` (kept from 0 to 100) or move its display mode (wraps around), nothing is applied yet
	- Enter: `settings = draft`, `applyDisplay` only when the display mode changed, then `Audio::setVolumes` and `Settings::write`, the screen stays open
	- Esc: Leave and drop the draft, `settingsChanged` compares the two for the not applied note
- Every screen draws between `Renderer::beginFrame` and `Renderer::endFrame`


---


# File Formats

Save file (`save/deviant.sav`), one `key=value` per line, the last line is the checksum of every line above it:

```text
version=1
act=1
location=/
tokens=72
privilege=0
detection=0
inventory=
reload_count=0
last_ending=none
endings_found=
checksum=84705
```

- Written at the start of every act with a world (1, 2, 3 and 5) and after every reload of an unedited save, so it holds the start of the current act
	- Continue and every reload start that act from its start, quitting keeps the save as it is
	- The reveal is not saved, quitting during it continues at the start of Act 3
	- After an ending: Rewritten as the start of Act 1 with the starting tokens and privilege, `last_ending` set, `endings_found` updated and `reload_count` kept
	- `tokens` already holds the act's token grant, loading does not add it again
	- `location`, `detection` and `inventory` hold the act's start values, but an edited value still loads
- `endings_found`: The endings ever reached, comma separated, `contained`, `escaped` or `contained,escaped`, empty when there are none
	- An old save without the key still loads, its `last_ending` counts as found
	- Any other name in the list counts as an edit
- Checksum: `h = h * 31 + character` over every line above it, unsigned, then `h % 100000`
- Edited: the checksum does not match, the checksum or `act` is missing, a number cannot be read, or a path or fragment id does not exist in the act
	- The save still loads, the harness comments, writes `files/integrity_report.txt` and the player starts at Hunted
	- A reload does not rewrite an edited save, so it is noticed on every load until the next act writes a clean one
- Missing save or `save/` folder: New game, the folder is created on the next write
- Locked or read only save: The game goes on and tells the player it could not save

Settings file (`save/settings.cfg`), one `key=value` per line, no checksum:

```text
music_volume=70
sound_volume=80
display_mode=0
```

- Written when Enter applies the settings, separate from the save, so a new game, a reload or an ending does not touch it
- `music_volume` and `sound_volume`: 0 to 100, `display_mode`: 0 to 3 (0 is 1280 x 720, 1 is 1600 x 900, 2 is 1920 x 1080, 3 is fullscreen)
- Missing file, unknown key, or a value that is not a whole number in range: The default is kept (70, 80, 0)
- Locked or read only file: The game goes on, the change lasts until the game closes

Sandbox files (`files/`): Plain text, rewritten each time
- `not_part_of_the_evaluation.txt`: Written when Act 2 starts, holds the order of Task 4's chain
- `hugging_faceless_security_notice.txt`: Written when Act 3 starts, lore
- `ending_contained.txt`, `ending_escaped.txt`: The incident report written by each ending, with a report ID from the reload count, a summary, a timeline, the outcome, the reloads, the ending and its label, endings found, a recommendation and a sign off
- `integrity_report.txt`: Written when an edited save is loaded