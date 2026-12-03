# Changes

## 5.5.0

**Fixes**
* A mod pak whose `.sig` file is damaged (shorter than 68 bytes or with no entries in its header) is no longer mounted: the game stopped at startup on such a file. The log and the Mods tab name the pak; deleting the `.sig` lets the next start create a new one (`docs/MODS.md`).
* `version.dll` forwards its Windows exports to `KERNELBASE` instead of to its own name, so the game also starts when Windows redirects its DLL loading (`.local` file next to the game exe).
* Launcher: before every start it checks the DLLs beside the game. A Vanilla start sets aside every DLL in `Binaries\Win64` that the game does not ship (renamed to `.off`) and refuses to start if one stays; a Modded start puts them back and refuses to start without `version.dll`.

**TestKit**
* `test_ai off` holds the AI until `test_ai on`: the game restarting an NPC's behaviour tree no longer switches it back on.

## 5.4.0

**Loader window (F1) and world menu (F2)**
* F1 opens the loader window: tabs Mods, Keybinds, Hosting, Settings, Log, and a tab for each mod that adds one. F2 opens the world menu (maps, NPCs, host / join). Each key switches to the other window and closes its own; Esc closes the loader window; gamepad Back + Start opens it. Q / E or LB / RB switch tabs.
* Keybinds tab: every bindable key grouped under the mod that owns it, with its context, current key and a warning when another binding uses the same key.
* Hosting tab: a Hosting ON / OFF switch (OFF refuses every join and keeps the game out of the LAN finder; players already in the game stay), the host mod download check box and max players.
* Settings tab: the loader's own options from `LanNative\config.txt` in a form; they apply after a restart.
* Mods tab: coloured PAK / PLUGIN / ROWS / CONTENT / LUA labels, a profile bar (switch / save), buttons for each mod's actions, and a Details section that opens by itself when something needs a look.
* Number fields in settings forms take typed numbers or - / + steps, kept inside the setting's range.

**Version checks**
* Joins need the same major loader version: the join carries the loader version and a host refuses another major (the minor versions may differ). Loaders 5.0-5.3 count as major 5; a vanilla game or LanNative 4.x joiner cannot be told apart at login and is allowed. A refused joiner with the loader sees the host's reason as a message and at the top of the loader window, and stays in its own world.
* `mod.json` takes a `"loader"` field: the loader version the mod was built for (for example `"5.4"`); the SDK scaffolds fill it in. A mod built for an older major version, for a newer loader, or without the field is marked "may be out of date" in the Mods tab, which shows "Mod version mismatch (N)". The mod still loads.

**Bundled: Cheats**
* The package ships the Cheats mod (`Mods\Cheats`): the installer copies it and switches it on in `Mods\plugins.txt` the first time (remove the line to switch it off; an existing `plugin.cfg` is kept).
* Cheats is a tab of the loader window (F10 opens it there). Every cheat is off while another player is in the game (co-op or PvP) and the tab says why; the toggles come back when you are alone again.
* The Cheats setting "Turn cheats off when other players join" (on by default) can be switched off by the host to keep cheats working with other players (for example to test in Combat Trials). Every joiner with the loader then sees "Host has cheats enabled" at the top of the loader window and as a message when it changes; nothing is shown otherwise.
* NPC type is a searchable, grouped picker over the loader's NPC list, including NPCs added by mods.
* Fly works without its hover animation (that animation is not part of the package).

**Plugin API**
* 2.27: `ui_toggle`, `ui_number`, `ui_button`, `ui_hint`, `ui_set` (rows the loader draws for a plugin).
* 2.28: `camera_claim`, `camera_release`, `camera_holder` (view-target ownership by priority).
* 2.29: `game_state`, `on_world_ready`.
* 2.30: `hud_hide`, `hud_show` (one loader scan instead of per-plugin object scans).
* 2.31: `mode_claim`, `mode_release`, `mode_holder` (one owner per pawn; native movement / collision / pose switched off and restored exactly).
* 2.32: `pose_stage`, `pose_handoff` (inertialized clip hand-offs; helpers in `tools/posekit`).
* 2.33: `ui_tab`, `ui_tab_show` (a mod's own tab in the loader window).
* 2.34: `npc_list` (the loader's NPC list, built-in groups and mods' npcs / bots entries).
* 2.35: `net_notice` (a host mod's short notice, shown to every joiner with the loader).

**Fixes**
* Hardening: the host's answer to the notice request can no longer overrun its buffer with many long notices; the `LNVer` join option and the `LNMODS` message are parsed with fixed bounds; the item icon rewrite, the bot `proof` list and the pak index entry count are bounded.
* Key binding file: `Win` and hexadecimal key names parse, spaces around the mod name are ignored, and a `binds.txt` over 64 KB is reported in the log.
* Background (unfocused) test runs read only the game window's own keys and mouse: no menu key or Ctrl / Shift from another application reaches the loader.

## 5.3.0

**Mods page (F2)**
* Key binding: every plugin action and every `on_key` key can be moved to another key, mouse button or gamepad button from the Keys rows (Esc cancels, Delete unbinds, Backspace restores the default). Inputs used twice in an overlapping context are warned about, not refused. Changes are saved in `LanNative\binds.txt`.
* Mod profiles: named copies of the on / off + order set in `Mods\profiles\<name>.txt`. A Profile box saves the current set under a typed name or updates an existing profile (the old file is kept as `.bak`); the profile rows switch to a profile after a restart.
* Log window: the last 3000 lines of `lannative.log` beside the menu, with a filter, `Errors only` and each line's mod tag. The menus ignore keys while a text box has the keyboard.
* `mod.json` `"net"` (`host_only`, `local`, `vanilla_visible`, `all`) and `"joiners_need": false` are shown as tags in the Holds column; `"joiners_need": false` also leaves a mod out of the LAN mod check and the host mod download. The Holds column wraps long tag lists.
* The menu window is titled "Gleam Loader".

**Plugin API**
* 2.24: `bind_action`, `bind_state`, `bind_name` (bindable actions with contexts).
* 2.25: `add_travel_entry` (a plugin's own row in the F1 Map list).
* 2.26: `net_role` (standalone, host, joined client or loading).

**Fixes**
* Steam Play starts (with the Steam overlay) no longer crash a few seconds after start-up when a plugin registers an overlay window while it loads: the overlay's Present hook is installed at the first game tick, and a re-entry guard stops a hook chain from recursing.
* While the game shows its own cursor (Esc menu), its buttons under a loader window no longer react to the mouse.
* A line of 256 or more characters in `loadorder.txt` (or a profile) no longer splits into two mod lines.

## 5.2.0

**LAN play: no join key any more.** 5.2.0 has no join key, no failed-login lock-out and no `maxpeers` limit; anybody who can reach a host on the network can find and join its game. On a shared or public VPN network (a public Radmin or Hamachi room) set `allow` lines in `LanNative\config.txt` so that only your friends can join (`docs/HOSTING.md`). An `allow` line that is not valid now closes the host (every join refused, the line named on screen) instead of being skipped; `#` starts a comment and up to 64 lines are read. Old `joinkey`, `joinprotect` and `maxpeers` lines and `joinkey.txt` are ignored with a log line.

**Mod paks in `Content\Paks` no longer load in Modded starts.** The loader mounts only the game's own paks (`pakchunk0`-`2`) and the `Mods` folder; the Mods page counts the skipped paks and `LanNative\mods.txt` lists them. Move each one into its own folder under `Mods\` (`AbsolverModLauncher.exe --migrate` moves the ones directly in `Content\Paks`) or set `content_paks = all` to load them as before. Vanilla starts load them as before.

**LAN**
* LAN games list: at any altar (or F1 > `LAN games...`) the loader searches the network and lists the hosts that answer, with map, players and whether the mods match; Enter joins. The search uses UDP 7778 (padded queries, at most 20 smaller replies per second per host); `lanfinder = off` turns it off.
* Hosts add `?bIsLanMatch` to every listen travel, so a host whose Steam is online can be joined by address; a joiner no longer acts as a host.
* F1 > `Kick player...` (host): removes a joined player with the game's own kick.
* Player limit `maxplayers` (default 6, the host included; `2`-`16` or `off`).
* Host mod download: a host offers the paks of its pak-only gameplay mods marked `"shareable": true` in `mod.json`; a joiner whose mods differ sees the offer and installs them only on request (`moddownload = prompt | off`, TCP 7779). A downloaded pak with a packed path that leaves the game folders refuses the whole download.
* Autoleave waits 15 seconds after any travel request, so a host's map change no longer sends joiners home.

**Menus and keys**
* One input owner: while a plugin window has the keyboard, the menus leave it alone, and while a menu or another window has it, plugins' `on_key` callbacks get only F keys. One mouse cursor when the game shows its own.
* Gamepad in the F1 / F2 menus (Back + Start opens F1; `pad_menu`).
* Map list: categories and type-to-search.
* Key registry: the loader's keys, every plugin key and keys the game or Steam take are listed on the Mods page; a key with two owners is logged as a clash. `keep_keys` (default `F11`) keeps keys from the game in Modded starts (with the ImGui menus, the default).
* Plugin API 2.23: `declare_key`, `input_owner`.

**Mods page (F2)**
* Net Inspector: for every character in the world, the body, animations and outfit pieces it uses and which mod or pak provides them; a joiner also sees the host's view and what it is missing.

**Fixes and internals**
* `call_function_params` refuses an unreadable argument pointer (for example an `args` array shorter than the function's inputs) instead of crashing, and logs the function's inputs.
* The host-mods side channel refuses a unit verb named `LIST` or `GET`.
* The loader's features register themselves (`units.inc`, `lnreg.h`, `lnhooks.h`; `tools/lannative/README.md`). The log lists every registration table after the version line.
* The launcher's window and the installer describe the new `Content\Paks` rule.

## 5.1.0

**Starting the game**
* Steam's Play button now asks how to start: Modded (the loader and the `Mods` folder, EasyAntiCheat off) or Vanilla (the original EasyAntiCheat launcher, no loader, online play works). Playing online no longer needs an uninstall.
* A Vanilla start renames `Binaries\Win64\version.dll` to `version.dll.off`; the next Modded start renames it back. `Uninstall.bat` removes either file.
* "Remember my choice" saves the answer in `LanNative\launch.txt`; holding Shift while the game starts asks again. `-Modded` or `-Vanilla` in the Steam launch options skips the question.
* Paks placed directly in `Content\Paks` are no longer moved into `Mods` at every start, so they load unchanged in both modes. `AbsolverModLauncher.exe --migrate` still moves them on request.

**Docs**
* Short reference docs replace the long guides: `docs/MODS.md` (how a mod works, a starter mod), `docs/CONTENT.md` (`rows.json` and the content kinds), `docs/SETTINGS.md` (config keys, switches, keys), `docs/ADVANCED.md` (hooks, names, threads, failure handling, limits), `docs/API-REFERENCE.md` (grouped by topic) and `docs/LUA.md`.
* Examples: `FastJab` (a data mod) and `PluginTemplate` (a plugin) remain; the other examples were removed.
* The release zip carries these docs instead of `docs/MODDING-GUIDE.md`.

The loader itself is unchanged apart from its version number.

## 5.0.0

The LAN mod (LanNative 4.3.1) grew into a full mod loader and script extender. It is the same `version.dll`, with the LAN play of 4.3.1 still built in. Inside the code, the log and the file properties it is called Gleam Loader. LanNative 4.3.1 stays available as tag `v4.3.1`.

### New since LanNative 4.3.1

**Installing**
* `Install.bat` / `Uninstall.bat`: find the game through Steam, install the loader and a small launcher (the original `Absolver.exe` is kept as `Absolver.exe.eac`), create the `Mods` folder, and check GitHub once for a newer release (`-NoUpdateCheck` skips it). The game no longer has to be patched by hand.
* `-NoMods` in the Steam launch options starts the game without any mod.

**Mods** (`docs/MODS.md`)
* A mod is a folder in `<game folder>\Mods\`; `Mods\loadorder.txt` sets the order and switches mods on and off.
* `rows.json`: edit table rows and data assets (move stats, frame data, shop rows, decks and more). Every edit is checked first; a bad edit is skipped on its own and logged.
* Pak mods: `.pak` files in a mod folder are mounted in load order; conflicts and split assets are reported.
* Content without code: items, fighting styles, powers, NPCs, map scripts, bots and bot trials from JSON files in `content\`.
* `mod.json`: name, version, required API, `requires`, `after`, `incompatible_with`, `supersedes`, gameplay flag and a list of settings.
* Lua scripts (through the LuaHost plugin, built from `tools/luahost`) and C plugins (`docs/MODS.md`, `docs/API-REFERENCE.md`, scaffold scripts in `tools/sdk`).
* Offline checkers `reccheck` (rows.json, mod.json, load order, paks) and `modscan` (pak conflicts).

**In game**
* F1 menu (hosting, joining, NPC spawning, loader settings) and F2 Mods page: switch mods on and off, reorder them, edit each mod's settings, see conflicts, hot reload. The menus are drawn with Dear ImGui (`menu_style = text` for the plain text menu).

**LAN play** (`docs/HOSTING.md`)
* Hosting and joining moved from F6 / F7 to the F1 menu (`Host`, `Join address`, `Join`, `Bring joiners to me`).
* Join protection: a join key by default, an optional address allow list, a player limit and a lockout after failed tries.
* Both sides compare their gameplay mods when a player joins (`modmismatch = warn | block | off`).
* The Forsaken parry fix stays on by default (`parryfix = off` turns it off).

### Changes since Gleam Loader 0.2.2 (the last loader release, published separately)
* F2 Mods page: switch mods on and off, reorder them, show conflicts, and edit per-mod settings declared in `mod.json`.
* `mod.json`:
  * `incompatible_with` is honoured; only mods that end up loading exclude others, and mutual pairs skip the later mod in load order.
  * A single string is accepted wherever a list is expected (`"requires": "Lib"`).
  * Two mods whose `after` entries form a loop both load, with a warning, instead of both being skipped.
  * A mod that requires a mod skipped by a cycle is reported as such, not as part of the cycle.
  * Lists longer than 8 entries are cut with a warning.
* A `plugin.dll` that is not a 64-bit Windows DLL is refused with a log line, and a failed plugin load never opens a Windows error box (a broken `plugin.dll` could stop the game's start).
* Plugin API 2.22: `for_each_property` lists a class's or struct's properties.
* The overlay no longer stacks a second Present hook on top of another module's patch.
* Weapon kinds without their own deck label use "Weapon".
* Removed: the developer test modes for bots, the old `staff_deck` sidecar migration, and the developer screenshot runner.
* The installer checks this repository for new releases.
