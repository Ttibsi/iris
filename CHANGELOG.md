### main / head

* `;lineno` command now toggles line numbers
* Simplified populating version command with rawterm version at build time in
python script
* added `;listbuf` and `;listmark` as aliases for `;lb` and `;lm`
* `dw` now moves the cursor to the start of the word being deleted
* `wqa` now closes previously unsaved windows after triggering a save

* When adding/removing newlines, the line numbers now adjust their padding
based on the number of digits in the line number. Padding would previously
not change when reaching `10` or `100` etc

### v0.0.4 | 27/Sept/2026
* `>` now intends the current line.
* `<` now dedents current line
* `<` and `>` now are part of the undo/redo system
* Implement `;!` to execute a shell command from the command bar
* Disabled continuous deployment in GHA. See `.github/workflows/build_artifact.yml`
for details
* `M<char>` now marks the current row to the given letter on the keyboard
* `;lm` now lists all marks in the current file in an overlay
* `--version` now states `Unknown` if the git tag/hash cannot be found
* Implemented a proper termination handler to present tracebacks when iris
crashes
* `;lb` now displays a list of open buffers as an overlay

* Resolve crash when user tries to switch top or bottom line outside of scope
* Resolved crash when the user tries to `delete word` past the end of a line
* Resolved defect that allowed unnamed buffers to be saved as `NO NAME`
* Improved performance around saving multiple files

### v0.0.3 | 17/Mar/2026
* Use `;e` to open a different file from within iris
* Keyboard commands `tt`, `tn`, `tp` to create and switch between tabs
* Display modified marker in the tab bar
* We now log the shell command called or the command entered in command mode
* `;wa` now saves all files and `;qa` quits all files
* `;lb` now shows all open buffers
* `dl` and `dw` now delete the current line and word
* Ensure the block cursor is restored when iris is closed
* Pressing backspace at the end of a tab width's worth of whitespace now
moves back that amount of space
* Use `wqa` to save and close all files
* Refactored how `;s` works for find and replace
* Added `;f` command to find a given string further on in the buffer
* Iris now handles horizontal scrolling when a line is longer than the screen
* Allow for specifying file to save to from command bar
* `e` key now moves cursor to end of the current word
* Add the version of the `rawterm` library used to the `--version` command
when making a release build

* Resolved issue with iris crashing after opening an existing file with 0 bytes
* Resolved issue where filename isn't centered in the status bar
* Resolved issue with `ctrl+bspace` inserting an `h`
* Resolved issue where the cursor would stay in the command bar when escaping
out of it
* Resolved issue where iris wouldn't resize after SIGCONT if the terminal had
been resized while backgrounded

### v0.0.2
* Added ability to jump to a line number entered as a command: `;42`
* Ensure the tab key inserts a correct number of spaces
* Updated how the version string displays
* Added warning when opening files that rely on tab chars (Makefiles, go files)
* Added new `-l` flag to cli to specify what line number to open a file at
    * Ensured this line number doesn't overflow the file length
* Added new undo and redo commands
* Added `J` and `K` to move current line up or down
* Added querying for the current git branch in a thread for the statusbar
* Added handling opening files in READONLY mode if the current user doesn't
have correct access rights

* Resolved bug with cursor entering incorrect text after recentering screen
* Resolved bug with screen not redrawing correctly when entering the middle
line number in the command bar
* Resolved bug where app would crash when moving the cursor vertically after
editing text
* Resolved issue with backspace at 0th char moving backwards over line numbers

### v0.0.1
* Initial user input handling, drawing basic UI to the screen
* Added line number display and handling
* Added opening a file from the CLI, or starting an empty file
* Added the following vim commands (see readme for any differences)
    * `a`, `A`, `b`, `f`, `F`, `g`, `G`, `h`, `i`, `j`, `k`, `l`
    * `o`, `O`, `r`, `w`, `x`, `z`, `;`, `~`, `[`, `]`, `_`, `$`
* Added unit testing with catch2 and integration testing with python/hecate
* Added handling of SIGWINCH and backgrounding/forwarding in linux
