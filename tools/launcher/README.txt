Absolver Mod Launcher
=====================

Asks how to start Absolver each time you press Play:

  Modded   the loader (version.dll) and the mods in the Mods folder. EasyAntiCheat is off. Offline and private LAN play only;
           never use it for the official online mode.
  Vanilla  the unmodified game: the original EasyAntiCheat launcher, EasyAntiCheat on, no loader, no Mods folder. Online play works.

Mod paks placed directly in Absolver\Content\Paks load only in Vanilla starts (the engine reads that folder itself). In Modded starts
the loader mounts the game's own paks and the Mods folder only; content_paks = all in LanNative\config.txt mounts them as well.

Remember the choice: tick "Remember my choice" in the question window. It is saved in
Absolver\Binaries\Win64\LanNative\launch.txt ("modded" or "vanilla"). To see the question again, hold Shift while the game starts
(after pressing Play), or delete launch.txt.

How it works
  Modded: Steam's Play button normally runs Absolver.exe, the EasyAntiCheat launcher, and EasyAntiCheat refuses a modified game.
  The game itself has an offline switch (-NoEAC); the launcher starts Absolver-Win64-Shipping.exe with it and waits for the game to exit.
  It starts the exe through a folder link (a junction, %LOCALAPPDATA%\GleamLoader\game, pointing at the game folder) that exists only
  while the game runs. Reason: after a Vanilla start Windows can keep loading DLLs from the game exe's own folder first for the normal
  path, and on recent Windows versions the old runtime DLL there then ends a direct start with error 0xC0000139. The link path is not
  affected. No game file is changed. If the link cannot be made (the drive is not NTFS), the game starts from its own folder.
  Vanilla: the launcher renames every mod DLL in Binaries\Win64 to <name>.off, so the game loads no loader, then runs the original
  launcher (Absolver.exe.eac) with your options and waits for the game to exit. A mod DLL is any DLL there that the game's own file
  list (Manifest_NonUFSFiles_Win64.txt in the game folder) does not name: version.dll and any other proxy DLL. If one cannot be
  renamed, or the file list cannot be read, the launcher does not start the game: EasyAntiCheat and online play never run with mod DLLs.
  The next Modded start renames them back; a Modded start without version.dll is refused.

Install: the installer (tools\installer\Install.bat) keeps the original Absolver.exe as Absolver.exe.eac and puts the launcher in its
place, so Steam's Play button shows the question. Uninstall.bat puts the original back.

Options (add them to the game's Steam launch options)
  -Modded   start modded without asking.
  -Vanilla  start vanilla without asking.
  -NoMods   start the loader without mods, if a mod stops the game from starting.
  -NoLink   Modded: start from the game folder itself, without the folder link.
  Anything else is passed on to the game (in both modes).
  AbsolverModLauncher.exe --migrate   moves the extra paks in Content\Paks into their own folders under Mods (they then load only in
                                      Modded starts, in Mods\loadorder.txt order).

Build: build.bat (MSVC Build Tools 2022, x64).

Problems: see Absolver\Binaries\Win64\LanNative\launcher.log (every start, the chosen mode, every argument and exit code is logged).
