<p align="center">
  <img src="src/appicon/256-apps-nanonote-plus.png" width="128" alt="Nanonote+ icon">
</p>

<h1 align="center">Nanonote+</h1>

Nanonote+ is a minimal note-taking tool forked from [Nanonote](https://github.com/agateau/nanonote), with a personal twist: file-saving and tab functionality.

![Screenshot](screenshot.png)

## What's different from Nanonote?

I'm a big fan of Nanonote's minimal design philosophy, but wanted to tailor it to my liking:

- **Tabs**: each note gets its own tab. `Ctrl+N` opens a new tab, `Ctrl+W` closes it, `Ctrl+Tab` or `Alt+1`…`Alt+9` switch between them. Tabs are named after the first line of the note.
- **Files**: `Ctrl+S` saves a note as a text file anywhere on disk, `Ctrl+Shift+S` saves it under a new name, and `Ctrl+O` opens existing text files. Any changes are autosaved.

- **Tabs come back**: Nanonote+ reopens your tabs when it starts.
- **Icon**: My personal twist on Nanonote's well-designed original- a slick monotone color with flair of red on the cap. 

Everything else works like Nanonote: automatic saving, checkable lists, clickable links, search and display options like "Always on Top".

## How it works:

Nanonote+ automatically saves anything you type. Each note gets its own tab, and notes can be saved to, or opened from, any text file. 

Being minimalist means no synchronisation, images or any advanced formatting. The only formatting is highlighting URLs and Markdown-like headings.

More shortcuts can be found in [docs/tips.md.](docs/tips.md)


## Download / Install:

Linux only.

Download the latest package from the [Releases page](https://github.com/mattjsim1/nanonote-plus/releases):

- `.deb` for Debian, Ubuntu, Linux Mint and other Debian-based distributions
- `.rpm` for Fedora, openSUSE and other RPM-based distributions

Then open the file with your software center, or install it from a terminal:

```
sudo apt install ./nanonote-plus_*.deb    # Debian, Ubuntu, Mint
sudo dnf install ./nanonote-plus-*.rpm    # Fedora
```
