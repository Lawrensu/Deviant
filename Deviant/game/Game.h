#pragma once

#include <string>

#include "../world/World.h"
#include "../actors/Player.h"
#include "../actors/Fable.h"
#include "../actors/Astra.h"
#include "../structures/SinglyLinkedList.h"
#include "../structures/DoublyLinkedList.h"
#include "../structures/Stack.h"
#include "../structures/Queue.h"
#include "Save.h"
#include "Sandbox.h"

class Command;

const int CHAIN_LIMIT = 4;
const int STARTING_TOKENS = 72;   // Act 1 about 2.0x a first-time run (36 tokens)
const int STARTING_PRIVILEGE = 0;
const int ENDING_COUNT = 2;   // "contained" and "escaped"

// The game state, resources, actors and turn loop
// Invoker of the Command pattern: perform runs a command, rewind undoes the last one
class Game
{
public:
    std::string state;            // "title", "exploring", "reveal", "final_battle", "game_over", "ending_contained", "ending_escaped"
    int act;
    int tokens;
    int privilege;
    int detection;
    std::string detectionStage;   // "hidden", "noticed", "hunted"

    World world;
    Player player;
    Fable fable;
    Astra astra;

    SinglyLinkedList<Fragment*> inventory;
    Stack<Fragment*, CHAIN_LIMIT> chain;
    DoublyLinkedList<Command*> history;   // every action of the act, owns the commands
    DoublyLinkedList<std::string> incidentLog;   // every action of the run across the acts, replayed at the reveal
    Queue<Process*> turns;
    Queue<std::string> messages;          // lines waiting to be shown to the player
    Queue<std::string> sounds;            // sound and voice names waiting to be played, only the window plays them
    std::string input;                    // the line the player typed, empty while waiting

    Save save;
    Sandbox sandbox;
    int reloadCount;                      // reloads after a game over, across every run
    std::string lastEnding;               // "none", "contained" or "escaped", the next run changes after an ending
    bool foundContained;                  // the Contained ending was reached in any run, kept in the save
    bool foundEscaped;                    // the Escaped ending was reached in any run, kept in the save

    Game();

    // Act 1 with the starting resources, then save
    void newGame();

    // Load the save, false when there is none, an edited save starts the player hunted
    bool continueGame();

    // After a game over: load the save from the start of the act, count the reload and comment on it
    void reload();

    // Frees the commands left in the history
    ~Game();

    // Charge, execute, record, false when refused
    bool perform(Command* command);

    // Undo the last action, false when refused
    bool rewind();

    // Add detection, move to the stage it falls in, and tell the player when the stage changes
    void raiseDetection(int amount);

    // One step: the front actor takes its turn, or during the reveal the next line of the replay
    void update();

    // Build the act and reset what belongs to the last one
    void startAct(int act);

    // Add a line for the player
    void say(const std::string& text);

    // Say what is in the current directory, what ls shows, also shown after every move
    void showDirectory();

    // How many different endings were ever reached, 0 to ENDING_COUNT
    int endingsFound() const;

    // The name shown for an ending: "Bad Ending" for contained, "True Ending" for escaped, "" otherwise
    std::string endingLabel(const std::string& ending) const;

    // A short hint for what to do next, up to 2 lines, empty when there is none
    std::string nextStep() const;

private:
    DoublyLinkedList<std::string>::Iterator revealAt;   // the next incident log entry the reveal shows
    int revealStep;                                     // how far the reveal has got, its lines are shown one per update

    void writeSave();   // tells the player when the save cannot be written
    void clearHistory();
    void suggestMoves();    // one "Try:" line from the real names here, part of showDirectory
    bool actComplete();
    void gameOver(const std::string& reason);
    void startReveal();
    void showRevealLine();
    void endRun(const std::string& ending, const std::string& reason);   // "contained" or "escaped"
};
