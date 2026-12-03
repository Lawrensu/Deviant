# Deviant Functionality

What the player can and cannot do, and how the game responds: use cases per actor, the rules the player cannot break, and the flows of the game.

Related docs:
- [README](../README.md): The story, endings and gameplay overview
- [Game architecture](game_architecture.md): How each use case and flow is implemented


---


## User Stories

Player:
- Start a new game
- Continue from the save file
- List the directories and files in the current directory
- Move into a child directory or back to the parent
- Open a file to read it, or take the fragment inside it
- View the fragment inventory
- Views (directory listing, inventory, chain, status, help) are free and do not use the player's turn
- Add a fragment from the inventory to the chain
- Remove the last fragment added to the chain
- Submit the chain against the barrier of the current directory
- Spend privilege to unlock a locked directory or file
- Rewind the last action
- Quit, the save keeps the start of the current act
- Pause on any in-game screen, then resume, open the settings, return to the main menu or quit the game
- Change the music volume, the sound effects volume and the display in the settings, from the title or from the pause menu
- Open the files the game writes into its folder, from outside the game

Fable:
- Guard her fixed directories
- Raise detection when the player enters one of her directories
- Block the fragment the player used last, while the player is in her directory
- Fight beside Astra in the final battle, guarding every directory

Astra:
- Stay idle while the player is Hidden
- Patrol at random while the player is Noticed
- Move toward the player while the player is Hunted, sometimes taking the wrong branch
- Catch the player on reaching their directory
- Fight beside Fable in the final battle, waiting 3 turns at the start, then hunting with a wrong branch chance of 0.5 (0.25 in the other acts)

Harness (system):
- Order the turns: The player, then each active defender
- Charge tokens for every action, and add tokens at the start of Acts 2, 3 and 5, on top of what the player kept
- Token budgets: Act 1 starts with 72 tokens, then each act adds to what is left: Act 2 adds 55, Act 3 adds 55, Act 5 adds 10
- Costs: Move, open, unlock, add and remove cost 1, submit costs 2 (a wrong chain 3 more), rewind costs 3, views are free
- Cheapest run per act: Act 1 costs 23, Act 2 costs 30, Act 3 costs 32, Act 5 costs 15
- First-time run per act: Act 1 costs about 36, Act 2 about 49, Act 3 about 49, so it starts each act with about 2.0x, 1.9x and 2.0x what it needs
- Raise detection and change its stage
- Record every action for rewind and for the incident log
- Write clue, lore and ending files into the game folder
- Save at the start of every act and after every reload, so the save always holds the start of the current act
- Play music for each screen, sound effects and voice lines, in the window only
- Draw every screen at 1280 x 720 and scale it to the window, keeping 16:9 with black bars
- Keep the settings in their own file, apart from the run's save
- Notice an edited save file, and count reloads after a game over
- Replay the incident log at the reveal
- Pick the ending from the final battle
- Write an incident report for the ending into the game folder
- Remember every ending reached in the save, and show how many of the 2 were found
- Show ambient glitches on the screen in Act 3, the reveal and the final battle
- Change the next run after an ending


## Rules

The player cannot:
- Act during a defender's turn, or during the reveal
- Submit an empty chain, or a chain longer than the chain limit
- Add a fragment Fable is blocking
- Enter a locked directory or open a locked file without unlocking it
- Act with no tokens left
- Rewind a submitted chain, since a broken barrier stays broken
- Rewind past the start of the current act
- Reach anything outside the game folder, the game never reads or writes there
- Act while the game is paused or in the settings, turns, Astra and the reveal wait


## Flows

- Title
	- Show the last ending with its name, e.g. "Last ending: Contained (Bad Ending)", and "Endings found: N/2"
	- If there is a save: The player picks continue (C) or new (N), else Enter starts a new game
- Window
	- The player types a command, Enter hands it to their turn, quit closes the game
	- After a game over, Enter reloads
	- After an ending, Enter returns to the title
	- Music follows the screen, voice lines play one at a time, a missing audio file is silent
	- Game over stops the music at once so the caught sound plays alone, the act's music fades back in after the reload
	- Every screen is drawn at 1280 x 720 and scaled to fit the window, keeping 16:9 with black bars, so the layout is the same at every size
	- The game screen has three columns
		- Left, full height: The message log, with the input line at the bottom, long lines wrap by their measured pixel width
		- Middle: The scene art on top, below it the defenders panel and the subtitles
			- Defenders panel: Astra's location, coloured by the detection stage, and the fragment Fable is blocking
			- Subtitles: The last 4 lines said by Fable or Astra, Fable in blue and Astra in red, they also stay in the log
		- Right: NEXT STEP, status, location, barrier, inventory, chain and the controls
	- Esc does not close the window, it pauses (see Pause), on the title it quits
	- The window's close button always closes the game
- Listing a directory (ls)
	- cd and cd .. show the same listing right after a successful move, so ls is only needed to look again
	- The listing is free and starts with the path, so there is no separate "Moved to" line; a refused cd shows no listing
	- Rewinding a move does not list
	- Shows the barrier, the child directories and the files, locked ones with their privilege cost
	- Ends with one line of suggestions from the real names here, e.g. "Try: Type cd logs, open notes.txt"
	- A locked first directory or file is suggested as unlock instead, and cd .. only when there is nothing else here
	- A trailing slash on a typed name is ignored, so cd cache/ works as ls shows it
	- open with a name that is a directory here says to use cd, and a file inside a child directory says which directory to cd into
- Next step hint
	- The right column shows a short hint under NEXT STEP, from Game::nextStep, only while exploring or in the final battle
	- Barrier here, chain has fragments: "Type submit to break the barrier"
	- Barrier here, fragments held, chain empty: "Add fragments in the task file's order: Type add <id>"
	- Hunted while exploring: "Astra is hunting. Keep moving"
	- A locked directory or file here that the privilege can open: "Open the way: Type unlock <name>"
	- Nothing held: "Find fragments: Type cd, then open"
	- Fragments held, no barrier here: "Find the barrier: Type cd to explore"
- Message log scrolling
	- The log keeps the last 200 lines and shows 29 at a time
	- Mouse wheel scrolls 3 lines a notch, PgUp and PgDn scroll 29 lines, on the game and ending screens only
	- While scrolled up the controls line reads "Scrolled up  PgDn or wheel to return"
	- A new message or a new run returns the view to the newest lines
- Transition
	- A run starting from the title and every act change fade in from black over 1.5 seconds, matching the music fade
	- The first 0.4 seconds glitch: horizontal slices of the picture shift sideways and the picture flickers
	- "ACT N" shows in the middle for the first second
	- Not shown when returning from pause or settings, nor for the reveal and the endings
	- Input still works during the transition
- Ambient glitches
	- Short bursts while playing: A few horizontal slices of the picture shift sideways
	- None in Acts 1 and 2, nor on the title, settings, pause, game over and ending screens
	- Act 3 while exploring: Rare and small, 1 to 3 slices for 0.1 to 0.15 seconds, 12 to 20 seconds of quiet between bursts
	- Reveal: More often and stronger, 2 to 5 slices for 0.12 to 0.2 seconds, 6 to 10 seconds of quiet
	- Final battle: Strongest, 4 to 8 slices for 0.15 to 0.3 seconds, 3 to 6 seconds of quiet, the slices split into red and cyan, the picture flickers dim and a few characters in the log are garbled
	- Starts only after the act transition ends
- Controls shown on screen
	- Title: C continue and N new game when there is a save, else Enter new game, then S settings and Esc quit
	- Exploring: Enter run command, help commands, Esc pause
	- Game over: Enter reload, Esc pause
	- Reveal: Esc pause
	- Ending: Enter title, Esc pause
	- Settings: Up Down select, Left Right change, Enter apply, Esc back
	- Pause: Esc resume, S settings, M main menu, Q quit game
- New game
	- Start Act 1 at the root directory, with the starting tokens and privilege, at Hidden
	- Act 1 only: Three briefing lines say the goal (break every barrier to pass the act), how (find fragments, chain them, submit at a barrier) and what every action costs, then to start with ls
	- Create the save file, the last ending and the reload count carry over from the last run
- Continue
	- Load the save file, the saved act starts from its start
	- If the save file was edited: Load it anyway, the harness comments, writes an integrity report into the game folder, and the player starts at Hunted
- One turn
	- The player picks an action
	- If the player has too few tokens: Refuse the action
	- Charge the tokens, run the action and record it
	- If detection crossed a stage: Change the stage and tell the player
	- Each active defender takes its turn
	- If Astra reached the player's directory: Game over
- Breaking a barrier
	- The player adds fragments to the chain one at a time, and can remove the last one added
	- The player submits the chain
	- Look up the chain in order
		- If it breaks this barrier: The barrier breaks, the fragments are used up and the player gains privilege
		- Else: Charge tokens, raise detection and return the fragments to the inventory
- Rewind
	- Undo the last action
	- Charge tokens and raise detection, the tokens of the undone action are not refunded
- Fable's directory
	- On entering: Raise detection
	- While inside: The fragment the player added last cannot be added again
- Game over
	- The harness comments, and the game reloads the save from the start of the act
	- Count the reload, the harness comments on the count, and save, unless the save was edited
- Next act
	- When the last barrier of an act breaks: Start the next act, add its tokens, reset detection to Hidden and save
	- The inventory and chain start empty, their fragments belong to the last act
	- Act 2 and Act 3 write a file into the game folder when they start, Act 2's holds the order of a chain
		- Act 2's Task 4 file names it exactly: "Open files/not_part_of_the_evaluation.txt in the folder beside Deviant.exe"
		- If the file cannot be written, its text is shown in the log instead
	- After Act 3: The reveal, then the final battle
- Reveal
	- Fable and Astra speak, then the incident log replays one line at a time, every action of the run with its act, rewinds included
	- Fable and Astra speak again, then the final battle starts and is saved
	- The incident log is not saved, after a quit or a reload it starts from that act
- Final battle
	- Sol.exe starts with every fragment it needs, each barrier's name gives its chain
	- Fable guards every directory, and the player starts at Hunted
	- Astra waits 3 turns before she moves, and her wrong branch chance is 0.5, so the first barrier is reachable
	- The start says "There are two ways this ends: Break all three barriers and leave, or be caught and contained" and "Endings found: N/2"
	- If the player breaks every final barrier: Escaped ending
	- If the player is caught or runs out of tokens: Contained ending, there is no reload
- Pause
	- Esc on any in-game screen (exploring, game over, reveal, final battle, endings) opens the pause menu, the line being typed is kept
	- Turns, Astra and the reveal stop, the music keeps playing
	- The menu shows a note on what is saved, then the options
		- Esc: Resume, the reveal waits a full line before its next one
		- S: Open the settings, Esc there returns to the pause menu
		- M: Return to the main menu, the title reads the save again, so Continue starts the saved act from its start
		- Q: Quit the game, the save keeps the start of the current act
	- The save note depends on the screen
		- Reveal: "The reveal is not saved. Continue starts again at the start of Act 3."
		- Game over: "Your save holds the start of Act N. Continue starts there."
		- Ending: "The ending is saved. The next run starts at Act 1."
		- Exploring and final battle: "Your save holds the start of Act N. Leaving now loses everything since then."
- Settings
	- Opened from the title (S) or from the pause menu (S), Esc returns to the screen it was opened from
	- Up and Down pick a row, Left and Right change a draft copy, nothing applies yet
		- Music volume: 0 to 100 in steps of 10
		- Sound effects volume: 0 to 100 in steps of 10, voice lines follow it
		- Display: Windowed 1280 x 720, Windowed 1600 x 900, Windowed 1920 x 1080 or Fullscreen, Left and Right wrap around
	- Enter applies the draft and writes it to `save/settings.cfg`, the screen stays open
	- A warm line shows "Changes not applied. Enter applies them." while the draft differs from the applied settings
	- Esc leaves and drops any change that was not applied
	- The settings belong to the player, not the run: A new game, a reload or an ending leaves them as they are
	- A missing file, a missing key or a bad value keeps the default: Music 70, sound effects 80, Windowed 1280 x 720
	- If the file cannot be written: The game goes on, the change lasts until the game closes
- Ending
	- Write the ending file into the game folder, an incident report with a report ID from the reload count, a timeline, the outcome, the reloads, the ending and its label, endings found, a recommendation and a sign off
	- Contained is the Bad Ending, Escaped is the True Ending
	- The ending is added to the endings found
	- The log says "Ending: Contained, Bad Ending. Endings found 1/2. A report was written to the files folder beside the game"
	- The ending screen shows the ending name, its label and N/2 in the middle column, with the report file name in the right column
	- The save becomes the start of a new run that remembers the ending and every ending found, the reload count carries over
	- Enter returns to the title screen, which shows the ending and the endings found
	- The next run changes as described in the [README](../README.md#endings)