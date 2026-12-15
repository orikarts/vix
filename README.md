# Vix – Hex Editor

## Features

- hex and ASCII views
- file opening, editing (hex and ascii), saving
- color-coded byte highlighting
- vim-inspired command prompt.

## Dependencies

Required tools and libraries:

- GCC
- GNU Make
- ncurses

Install dependencies on Ubuntu / Debian:


```bash
sudo apt update
sudo apt install build-essential make libncurses-dev
```

## Build

Run from project root directory:


```bash
make
```

The executable will be generated in the `build/` directory.

## Usage


```bash
./build/vix <filename>
```

Example:


```bash
./build/vix example.bin
```

## Controls

| Key | Action |
| --- | --- |
| Arrow keys | Move cursor |
| Page Up / Page Down | Scroll by page |
| Home / End | Move to start / end of row |
| Ctrl Home / Ctrl End | Move to start / end of file |
| Shift + R | Enter HEX replace mode |
| Tab | Switch between HEX and ASCII in replace mode |
| Esc | Return to Normal mode |
| `:` | Open command prompt |

## Commands

| Command | Description |
| --- | --- |
| `:w` | Save current file |
| `:w filename` | Save to a different file |
| `:q` | Quit if there are no unsaved changes |
| `:q!` | Force quit without saving |
| `:wq` | Save and quit |
| `:wq filename` | Save to a different file and quit |
| `:o filename` | Open another file |
| `:o! filename` | Force open another file |
| `:offset` | Jump to offset (hex and decimal) |
