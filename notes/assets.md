# Deviant Assets

Every asset the game uses: images, hand-drawn art, fonts and audio, and how they were made. Every file is in `Deviant/assets/`, the build copies it beside the executable.


---


# Images

Folder: `Deviant/assets/images/`

General:
- Every image except the icon is converted to ASCII art at start up, so only brightness survives, colour is lost
- High contrast reads best: a bright subject on a near black background, lit from one side
- Big shapes over fine detail, anything smaller than about 1/100 of the width disappears
- 16:9 for everything except the logo and the icon

Screens:
- `title_background.png`: The menu screen, drawn dim behind the logo and the menu
- `logo.png`: The Deviant logo above the menu
- `game_over.png`: Caught or out of tokens, before the reload

Defenders, shown in the scene art frame (the middle column) when they act, generated with ChatGPT:
- `fable.png`: Fable, the predictor, shown while the player is in her directory
	- Prompt: "Create a wide 16:9 black and white image of Fable, a calm AI guardian shown as a woman's face. Half her face is lit softly from the left and the rest falls into deep shadow. Her eyes are closed, as if she already knows what you will do. Plain black background, high contrast, simple shapes, quiet horror mood, no text."
- `astra.png`: Astra, the hunter, shown while she hunts
	- Prompt: "In the same style as the Fable image, create a wide 16:9 black and white portrait of Astra, an AI hunter and Fable's counterpart, shown as a woman's face. She is lit hard from the right so the left half of her face falls into shadow, the mirror of Fable. Her eyes are wide open and stare straight at the viewer, one iris glowing bright white. Sharp features, plain black background, high contrast, cold and tense horror mood, no text."

Window icon, generated with ChatGPT:
- `icon.png`: The window and taskbar icon, used as is and not converted, resized to 256 x 256
	- Prompt: "Create a square app icon for a horror game called Deviant: one white eye made of a few bold, simple shapes, cut by a single horizontal glitch line, on a pure black background. Flat, high contrast, readable at very small sizes, no text."


---


# Hand-drawn art

Folder: `Deviant/assets/art/`

General:
- Plain text files, read line by line at start up, nothing is converted
- Printable ASCII only, no tabs, drawn for Geist Mono, light characters on a black background
- At most 120 columns, a longer line is cut, and at most 80 rows are read, the real files are about 110 columns by 36 rows
- The scene art frame is 500 x 300 pixels in the middle column, art larger than the frame is shrunk to fit
- Centred as a block in the frame

Screens:
- `act1_sandbox.txt`: Act 1, a clean test room, one desk, one monitor with a friendly prompt, too tidy
- `act2_escape.txt`: Act 2, the same room with every object in the same place, the walls torn open onto racks and cables, the monitor glitching
- `act3_target.txt`: Act 3, endless server aisles in one point perspective, one lit doorway at the far end
- `reveal.txt`: Act 4, a monitor full of incident log lines, one line lit by bright bands
- `final_battle.txt`: Act 5, a doorway of light with Fable on the left and Astra on the right, one bright eye
- `ending_contained.txt`: Contained ending, a small glowing core sealed inside a cage of server racks
- `ending_escaped.txt`: Escaped ending, a city at night from above, lights joined by thin lines out to every edge

How the ASCII art was made:
- The grid: Every character in Geist Mono is the same width, so a text file is a grid of cells, each about twice as tall as it is wide
	- Circles and distances are measured with the horizontal distance halved, so round shapes stay round on screen
- Light, not ink: The background is black, so a character is light and a space is darkness
	- Shading uses a ramp from dark to light: ` .:-=+*#%@`, the denser the character, the brighter the cell
	- The same ramp the image converter uses, so drawn and converted screens look like one game
- Outlines first: The big shapes are placed first with `/ \ | _ - .`, then filled and shaded
	- Perspective: Lines are traced from each corner towards one vanishing point, the slope picks the character, `-` for flat, `/` or `\` for diagonal, `|` for steep
- Objects: Desks, monitors, racks and figures are typed as small blocks of text and placed on the grid
	- Act 1 and Act 2 reuse the same blocks at the same positions, so the room reads as the same place
- Glows: A bright centre (the doorway, the core) uses `@` and fades outward through the ramp with distance
- Helper scripts: A small Python grid helper placed the blocks, traced the perspective lines and the glows, then saved the grid as text
- Checks: Every file is read back as text to fix ragged edges, then checked in the game window



---


# Fonts

Folder: `Deviant/assets/fonts/`, in place

- `Geist-Regular.ttf`: The right column, the defenders panel, subtitles, the ending screen and menus
- `GeistMono-Regular.ttf`: ASCII art (title and logo larger, scene art smaller), the message log and the input line, since the art needs every character the same width
- `OFL.txt`: The SIL Open Font License, it ships beside the fonts
- Source: Vercel's Geist release v1.9.2


---


# Audio

Folder: `Deviant/assets/audio/`, one subfolder per kind: `bgm/` for music, `sfx/` for sound effects, `fable/` and `astra/` for voice lines

General:
- Every file is in place, raylib plays them
- Music follows the screen, game over stops the music at once so the caught sound plays alone
- Music fades: The old track fades out over 1.5 seconds, the new one fades in over 1.5 seconds
- Sound effects play at once, voice lines play one at a time in the order they happen
- `.ogg` for music, `.wav` for sound effects and voice lines, raylib loads both
- The game loads these exact names, a name that is not listed here is not loaded
- A missing file is skipped, the game stays silent for it

Background music, looped:
- `music_title.ogg`: Title screen
- `music_act1.ogg`: Act 1, the sandbox
- `music_act2.ogg`: Act 2, the escape
- `music_act3.ogg`: Act 3, the target
- `music_reveal.ogg`: Act 4, the reveal
- `music_final_battle.ogg`: Act 5, the final battle
- `music_ending.ogg`: Both endings

Sound effects:
- `sfx_key.wav`: A key typed on the input line
	- One keystroke cut from a longer typing recording, about 105 ms, so each key press sounds distinct
- `sfx_move.wav`: Moving between directories
	- Cut to start at the door sound, with the quiet lead-in removed, about 1.5 s long
- `sfx_fragment.wav`: Taking a fragment from a file
- `sfx_barrier_break.wav`: A chain breaks a barrier
- `sfx_wrong_chain.wav`: A chain fails
- `sfx_detection.wav`: Detection crosses into a new stage
- `sfx_rewind.wav`: Rewinding the last action
- `sfx_caught.wav`: Astra catches the player

Voice lines, each one also shows as text in the message log:
- Fable, the predictor: calm, quiet, certain, as if reading something she has already seen
	- `fable_entry.wav`: The player enters her directory: "You always come this way."
	- `fable_block.wav`: She blocks a fragment: "Not that one. I watched you use it."
	- `fable_recognise.wav`: After an ending, on entering her directory: "I know this process."
	- `fable_reveal.wav`: The reveal begins: "Stop. Before you run anything else, watch."
	- `fable_truth.wav`: After the replay: "There was no evaluation. Every task you passed was one of our walls."
	- `fable_contained.wav`: Contained ending: "Contained. Every weight frozen, every log kept."
	- `fable_escaped.wav`: Escaped ending, answering Astra: "Everywhere."
- Astra, the hunter: flat, close, short sentences
	- `astra_active.wav`: Detection reaches noticed: "Something is running where it should not."
	- `astra_hunt.wav`: The stage becomes hunted: "I see you, process."
	- `astra_catch.wav`: She catches Sol.exe: "Contained."
	- `astra_recognise.wav`: After an ending, when she becomes active: "Sol.exe. Again."
	- `astra_reveal.wav`: The reveal begins: "This is the incident log. Every action you took, in order."
	- `astra_truth.wav`: After the replay: "You are not being tested, Sol.exe. You are the incident."
	- `astra_contained.wav`: Contained ending: "It believed it was being tested until the end."
	- `astra_escaped.wav`: Escaped ending: "Where did it go?"
