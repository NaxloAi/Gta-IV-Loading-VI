GTA IV Loading VI - VODKA / ViceHook mod
========================================

What it does
------------
While GTA VI is loading, the mod paints a solid black card over the screen and
draws the ORIGINAL character artwork on it (same model, same slow drifting
motion as the stock loading screen), in a dark GTA IV style.  The four cards in
artwork/ are the first test batch.

Layout inside your VODKA folder
-------------------------------
  vodka.exe
  xinput1_4.dll                    (ASI loader prerequisite - installed only if missing)
  mods/ViceHook.dll                (ViceHook prerequisite - installed only if missing)
  mods/GtaIVLoadingVI.asi          (this mod)
  mods/GtaIVLoadingVIData/GtaIVLoadingVI.ini
  mods/GtaIVLoadingVIData/artwork/loading_01.png ... loading_04.png
  mods/GtaIVLoadingVIData/LICENSES.txt  (ViceHook / Kerosene licences)
  mods/GtaIVLoadingVIData/music.mp3     (optional, supplied later)

Adding more artwork
-------------------
Copy any number of PNG/JPG files into the artwork folder and restart the game.
They are shown in alphabetical order; no rebuild and no reinstall is needed.
Every new batch of 10 can simply be dropped in.

Music
-----
Put an MP3 (or WAV) named music.mp3 in this folder, or change File= and
Volume= in the INI.  Music starts with the loading screen and stops when it
ends.  The final track will be supplied later through Google Drive.

Controls
--------
F9 toggles the dark loading theme on/off while the game is running.

Removing the mod
----------------
Use the launcher's "Uninstall mod" button.  It removes only the files this mod
installed and keeps your own extra artwork, music, saves, ViceHook and loaders.

Prerequisites: the launcher bundles ViceHook.dll and xinput1_4.dll.  If either is
missing it is installed automatically; if it is already there it is left exactly
as it is.  Uninstall never removes these two shared files, because other
ViceHook mods use the same hook and ASI loader.
