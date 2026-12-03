# Getting Started

How to build, run and play Deviant. This doc covers:
- Requirements
- Building and running
- Playing, with the core commands
- Text mode and the concept demos
- Where the game writes

Related docs:
- [README](../README.md): The story and gameplay overview
- [Game functionality](game_functionality.md): What the player can and cannot do
- [Game architecture](game_architecture.md): Folder layout and build notes


---


# Requirements

- Windows
- Visual Studio 2022 with the "Desktop development with C++" workload
- raylib is vendored in `Deviant/vendor/raylib`, nothing else to install


---


# Build and Run

1. Clone the repository
2. Open `Deviant.sln` in Visual Studio
3. Pick x64 and Debug or Release
4. Build the solution
5. Run with F5 (debug) or Ctrl+F5 (no debugger)

- The executable is in `Deviant/bin/<Config>/`, with `assets/` copied beside it after every build


---


# Playing

Title screen:
- If there is a save: C continues, N starts a new game
- Else: Enter starts a new game
- Esc closes the game

In the game:
- Type a command and press Enter
- `help` lists the commands
- Views are free and do not use your turn
- PgUp and PgDn, or the mouse wheel, scroll back through the last 200 message lines
- A new message jumps back to the newest lines

Core commands:
- `ls`: List the directories and files here
- `inventory`: Show your fragments
- `chain`: Show the chain being built
- `status`: Show tokens, privilege and detection
- `cd <directory>`, `cd ..`: Move into a child directory or back to the parent
- `open <file>`: Read a file, or take the fragment inside it
- `unlock <name>`: Spend privilege to unlock a directory or file
- `add <fragment>`: Add a fragment to the chain
- `remove`: Remove the last fragment added to the chain
- `submit`: Submit the chain against the barrier of the current directory
- `rewind`: Undo your last action
- `quit`: Close the game, the save keeps the start of the current act

After a game over, Enter reloads. After an ending, Enter returns to the title.


---


# Other Modes

Run both from a terminal in the bin folder, for example `Deviant/bin/Debug/`:

- Text mode: `Deviant.exe --text`
	- Plays the whole game in the console, no window and no audio
	- Type `continue` or `new` at the title when there is a save, `quit` to leave
- Demos: `Deviant.exe --demo <concept>`
	- Prints a console demo of one assessed concept, no window
	- Concepts: `inheritance`, `polymorphism`, `hash_table`, `singly_linked_list`, `doubly_linked_list`, `stack`, `queue`, `tree`, `iterator`, `command`
	- Without a concept, or with an unknown one, the usage and the concept list are printed


---


# Where the Game Writes

- `save/deviant.sav`: The save file, beside the executable
- `files/`: Clue, lore and ending files, beside the executable
- Nothing is read or written outside the game folder
- Delete `save/` to start fresh
