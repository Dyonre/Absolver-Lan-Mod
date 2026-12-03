// AbsolverModLauncher - asks "Modded or Vanilla?" and starts Absolver that way.
// Modded: starts the game exe directly with -NoEAC so proxy-DLL mods (the loader's version.dll etc.) load. Steam's Play button
// normally runs Absolver.exe, the EasyAntiCheat launcher, which refuses modded DLLs; the game exe has its own offline switch (-NoEAC).
// Vanilla: renames every mod DLL in Binaries\Win64 (version.dll and any other DLL the game's own file list does not name) to <name>.off,
// refuses to start if one is left, and runs the original EasyAntiCheat launcher (Absolver.exe.eac, kept by the installer) with
// EasyAntiCheat on. Modded renames them back and refuses to start without version.dll. Extra paks in Content\Paks load in Vanilla starts; in Modded starts
// the loader mounts only the game's own paks and the Mods folder (its setting content_paks = all mounts them as well).
// The choice can be remembered (LanNative\launch.txt: "vanilla" or "modded"); holding Shift while the game starts asks again.
// Use: double-click it in the game folder, or Steam > Properties > Launch options:  "<path>\AbsolverModLauncher.exe" %command%
// Flags: -Modded / -Vanilla (skip the question), --setup (copy the Steam launch option to the clipboard),
// --migrate (move non-vanilla paks from Content\Paks into Mods\ and exit), -NoMods (passed to the game; the mod loader honours it),
// -NoLink (Modded: start from the game folder itself instead of through the folder link %LOCALAPPDATA%\GleamLoader\game).
// It also works installed AS Absolver.exe (what the installer does): Steam's Play button then shows the question with no launch option.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <shellapi.h>
#include "args.h"
#include "link.h"
#pragma comment(lib, "comctl32.lib")   // TaskDialogIndirect needs Common Controls 6, hence the manifest dependency below
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define APPID "473690"
#define GAME_EXE L"Absolver-Win64-Shipping.exe"
#define REL_BIN L"Absolver\\Binaries\\Win64"

static wchar_t g_log[MAX_PATH];
static void logf_(const wchar_t *fmt, ...) {
    if (!g_log[0]) return;
    wchar_t msg[1200]; va_list ap; va_start(ap, fmt); _vsnwprintf(msg, 1199, fmt, ap); va_end(ap); msg[1199] = 0;
    SYSTEMTIME t; GetLocalTime(&t);
    wchar_t line[1400]; int n = swprintf(line, 1400, L"[%04d-%02d-%02d %02d:%02d:%02d] launcher: %ls\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, msg);
    char u8[4200]; int b = WideCharToMultiByte(CP_UTF8, 0, line, n, u8, sizeof u8, NULL, NULL);
    HANDLE h = CreateFileW(g_log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, u8, b, &w, NULL); CloseHandle(h); }
}
static void fail(const wchar_t *text) { logf_(L"ERROR: %ls", text); MessageBoxW(NULL, text, L"Absolver Mod Launcher", MB_OK | MB_ICONERROR); }
static int exists(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }

// A game root is a folder that contains Absolver\Binaries\Win64\Absolver-Win64-Shipping.exe.
static int is_game_root(const wchar_t *root) {
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls\\%ls", root, REL_BIN, GAME_EXE); return exists(p);
}
static int proc_running(const wchar_t *exe) {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return 1;   // cannot tell: assume yes
    PROCESSENTRY32W e = { sizeof e }; int found = 0;
    for (BOOL ok = Process32FirstW(s, &e); ok; ok = Process32NextW(s, &e)) if (!_wcsicmp(e.szExeFile, exe)) { found = 1; break; }
    CloseHandle(s); return found;
}

// Mode check. Mod DLLs = the *.dll files in Binaries\Win64 that the game's own file list (Manifest_NonUFSFiles_Win64.txt in the game
// folder) does not name: the loader's version.dll and any other proxy DLL. Vanilla parks them as <name>.off and starts only when none
// is left; Modded puts parked ones back and starts only when version.dll is there. No list of DLL names is built in.
static char *g_manifest;   // file list text, NUL-terminated; NULL if it could not be read
static void load_manifest(const wchar_t *root) {
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\Manifest_NonUFSFiles_Win64.txt", root);
    FILE *f = _wfopen(p, L"rb"); if (!f) { logf_(L"mode check: cannot read %ls", p); return; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n > 0 && n < 64 * 1024 * 1024 && (g_manifest = (char *)malloc(n + 1)) != NULL) { g_manifest[fread(g_manifest, 1, n, f)] = 0; }
    fclose(f);
    logf_(L"mode check: game file list %ls (%ld bytes)", g_manifest ? L"read" : L"NOT usable", n);
}
// Lists mod DLLs in bin: parked = 0 looks at *.dll, parked = 1 at *.dll.off (names without ".off"). Writes up to max names, returns the count.
static int mod_dlls(const wchar_t *bin, int parked, wchar_t (*names)[MAX_PATH], int max) {
    wchar_t pat[MAX_PATH]; swprintf(pat, MAX_PATH, parked ? L"%ls\\*.dll.off" : L"%ls\\*.dll", bin);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd); int n = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        size_t len = wcslen(fd.cFileName);
        if (parked) { if (len < 8 || _wcsicmp(fd.cFileName + len - 8, L".dll.off")) continue; fd.cFileName[len - 4] = 0; }
        else if (len < 4 || _wcsicmp(fd.cFileName + len - 4, L".dll")) continue;   // *.dll also matches *.dllx in 8.3 names
        if (manifest_lists_bin(g_manifest, fd.cFileName)) continue;
        if (n < max) wcscpy(names[n], fd.cFileName);
        n++;
    } while (FindNextFileW(h, &fd));
    FindClose(h); return n;
}
#define MAX_MOD_DLLS 32
// Vanilla: park every mod DLL, then check none is left. Returns 1 when the folder is vanilla.
static int make_vanilla(const wchar_t *bin) {
    if (!g_manifest) {
        fail(L"Vanilla start refused: the game's file list (Manifest_NonUFSFiles_Win64.txt in the game folder) could not be read, so the launcher "
             L"cannot check that no mod DLL is left beside the game.\n\nIn Steam: right-click Absolver > Properties > Installed Files > Verify integrity of game files, "
             L"then run the Gleam Loader installer again.");
        return 0;
    }
    wchar_t names[MAX_MOD_DLLS][MAX_PATH]; int n = mod_dlls(bin, 0, names, MAX_MOD_DLLS);
    for (int i = 0; i < n && i < MAX_MOD_DLLS; i++) {
        wchar_t dll[MAX_PATH], off[MAX_PATH]; swprintf(dll, MAX_PATH, L"%ls\\%ls", bin, names[i]); swprintf(off, MAX_PATH, L"%ls.off", dll);
        if (MoveFileExW(dll, off, MOVEFILE_REPLACE_EXISTING)) logf_(L"vanilla: %ls -> %ls.off", names[i], names[i]);
        else logf_(L"vanilla: could not rename %ls (Windows error %lu)", names[i], GetLastError());
    }
    n = mod_dlls(bin, 0, names, MAX_MOD_DLLS);
    if (n == 0) { logf_(L"mode check: vanilla, no mod DLL in Binaries\\Win64"); return 1; }
    wchar_t m[1600]; int w = swprintf(m, 1600, L"Vanilla start refused: %d mod DLL(s) are still beside the game, and EasyAntiCheat / online play must never run with them:\n", n);
    for (int i = 0; i < n && i < MAX_MOD_DLLS && w > 0 && w < 1400; i++) w += swprintf(m + w, 1600 - w, L"\n  %ls", names[i]);
    if (w > 0 && w < 1500) swprintf(m + w, 1600 - w, L"\n\nClose anything that uses them (the game?) and try again, or start Modded.");
    fail(m); return 0;
}
// Modded: put parked mod DLLs back, then require the loader. Returns 1 when the folder is modded.
static int make_modded(const wchar_t *bin) {
    wchar_t names[MAX_MOD_DLLS][MAX_PATH]; int n = mod_dlls(bin, 1, names, MAX_MOD_DLLS);
    for (int i = 0; i < n && i < MAX_MOD_DLLS; i++) {
        wchar_t dll[MAX_PATH], off[MAX_PATH]; swprintf(dll, MAX_PATH, L"%ls\\%ls", bin, names[i]); swprintf(off, MAX_PATH, L"%ls.off", dll);
        if (exists(dll)) logf_(L"modded: %ls and %ls.off both exist: kept %ls", names[i], names[i], names[i]);
        else if (MoveFileExW(off, dll, 0)) logf_(L"modded: %ls.off -> %ls", names[i], names[i]);
        else logf_(L"modded: could not rename %ls.off back (Windows error %lu)", names[i], GetLastError());
    }
    wchar_t dll[MAX_PATH]; swprintf(dll, MAX_PATH, L"%ls\\version.dll", bin);
    if (!exists(dll)) {
        fail(L"Modded start refused: the Gleam Loader (version.dll in Absolver\\Binaries\\Win64) is not installed, so the game would start without the loader "
             L"or mods.\n\nRun the Gleam Loader installer again, or start Vanilla.");
        return 0;
    }
    n = mod_dlls(bin, 0, names, MAX_MOD_DLLS);
    logf_(L"mode check: modded, %d mod DLL(s) in Binaries\\Win64 incl. version.dll", n);
    return 1;
}

// The question. Returns MODE_MODDED, MODE_VANILLA, or MODE_ASK if the window was closed; *remember = the checkbox.
static int ask_mode(int *remember) {
    TASKDIALOG_BUTTON b[] = {
        { 100 + MODE_MODDED,  L"Modded\nGleam Loader and the mods in the Mods folder. Offline and private LAN only." },
        { 100 + MODE_VANILLA, L"Vanilla\nThe unmodified game with EasyAntiCheat, as if the loader were not installed. Online play works." },
    };
    TASKDIALOGCONFIG c = { sizeof c };
    c.dwFlags = TDF_USE_COMMAND_LINKS | TDF_ALLOW_DIALOG_CANCELLATION;
    c.pszWindowTitle = L"Absolver";
    c.pszMainInstruction = L"How do you want to start Absolver?";
    c.pButtons = b; c.cButtons = 2; c.nDefaultButton = 100 + MODE_MODDED;   // ids 1/2 are IDOK/IDCANCEL: closing the window must not pick a mode
    c.pszVerificationText = L"Remember my choice (hold Shift while starting the game to see this again)";
    c.pszFooter = L"Mod paks in Absolver\\Content\\Paks load only in Vanilla starts. Modded loads the Mods folder.";
    int pressed = 0; BOOL ver = FALSE;
    HRESULT hr = TaskDialogIndirect(&c, &pressed, NULL, &ver);
    if (FAILED(hr)) { logf_(L"prompt: TaskDialogIndirect failed (0x%08lX)", (unsigned long)hr); return MODE_ASK; }
    *remember = ver;
    return (pressed == 100 + MODE_MODDED || pressed == 100 + MODE_VANILLA) ? pressed - 100 : MODE_ASK;
}

// Vanilla start: no loader DLL, then the original EasyAntiCheat launcher with the user's args (never -NoEAC). Waits for the game so
// Steam sees one session (the EAC launcher itself exits once the game is up).
static int start_vanilla(const wchar_t *root, const wchar_t *bin, const wchar_t *self, int argc, wchar_t **argv) {
    wchar_t eac[MAX_PATH], cl[4096];
    swprintf(eac, MAX_PATH, L"%ls\\Absolver.exe.eac", root);                 // the installer keeps the original here
    if (!exists(eac)) {                                                       // launch-option setup: Absolver.exe is still the original
        swprintf(eac, MAX_PATH, L"%ls\\Absolver.exe", root);
        if (!exists(eac) || !_wcsicmp(eac, self)) {
            fail(L"Vanilla needs the game's original Absolver.exe (the installer keeps it as Absolver.exe.eac) and it is missing.\n\n"
                 L"In Steam: right-click Absolver > Properties > Installed Files > Verify integrity of game files, then run the Gleam Loader installer again.");
            return 7;
        }
    }
    if (!make_vanilla(bin)) return 8;
    if (build_game_cmdline(cl, 4096, eac, 0, argc, argv) < 0) { fail(L"Command line too long."); return 5; }
    logf_(L"starting the EasyAntiCheat launcher: %ls", cl);
    STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi;
    if (!CreateProcessW(eac, cl, NULL, NULL, FALSE, 0, NULL, root, &si, &pi)) {
        wchar_t m[200]; swprintf(m, 200, L"Could not start the EasyAntiCheat launcher (Windows error %lu).", GetLastError()); fail(m); return 6;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0; GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    logf_(L"EasyAntiCheat launcher exited: code 0x%08lX", code);
    DWORD t0 = GetTickCount(); int seen = 0;
    while (proc_running(GAME_EXE)) { seen = 1; Sleep(2000); }               // the game runs under EAC: polled by name, not by handle
    if (seen) logf_(L"game exited after %lu s", (GetTickCount() - t0) / 1000);
    else logf_(L"no %ls was running after the EasyAntiCheat launcher exited", GAME_EXE);
    return 0;
}
// Fallback when the launcher is not inside the game folder: SteamPath + libraryfolders.vdf ("path" entries).
static int find_in_steam(wchar_t *root) {
    wchar_t steam[MAX_PATH]; DWORD sz = sizeof steam; HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &k) != ERROR_SUCCESS) return 0;
    LONG r = RegQueryValueExW(k, L"SteamPath", NULL, NULL, (BYTE *)steam, &sz); RegCloseKey(k); if (r != ERROR_SUCCESS) return 0;
    for (wchar_t *c = steam; *c; c++) if (*c == L'/') *c = L'\\';
    wchar_t cand[MAX_PATH]; swprintf(cand, MAX_PATH, L"%ls\\steamapps\\common\\Absolver", steam);
    if (is_game_root(cand)) { wcscpy(root, cand); return 1; }
    wchar_t vdf[MAX_PATH]; swprintf(vdf, MAX_PATH, L"%ls\\steamapps\\libraryfolders.vdf", steam);
    FILE *f = _wfopen(vdf, L"rb"); if (!f) return 0;
    char line[1024]; int found = 0;
    while (!found && fgets(line, sizeof line, f)) {
        char *p = strstr(line, "\"path\""); if (!p) continue;
        p = strchr(p + 6, '"'); if (!p) continue; char *q = strchr(++p, '"'); if (!q) continue; *q = 0;
        wchar_t lib[MAX_PATH]; MultiByteToWideChar(CP_UTF8, 0, p, -1, lib, MAX_PATH);
        wchar_t clean[MAX_PATH]; int j = 0;                                   // vdf escapes backslashes as "\\"
        for (int i = 0; lib[i] && j < MAX_PATH - 1; i++) { if (lib[i] == L'\\' && lib[i + 1] == L'\\') i++; clean[j++] = lib[i]; }
        clean[j] = 0;
        swprintf(cand, MAX_PATH, L"%ls\\steamapps\\common\\Absolver", clean);
        if (is_game_root(cand)) { wcscpy(root, cand); found = 1; }
    }
    fclose(f); return found;
}
static void copy_to_clipboard(const wchar_t *text) {
    size_t bytes = (wcslen(text) + 1) * sizeof(wchar_t);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, bytes); if (!g) return;
    memcpy(GlobalLock(g), text, bytes); GlobalUnlock(g);
    if (OpenClipboard(NULL)) { EmptyClipboard(); SetClipboardData(CF_UNICODETEXT, g); CloseClipboard(); } else GlobalFree(g);
}

// <game>\Mods: where every non-vanilla pak lives. Created here (and by the DLL) so the folder is there before the first mod is added.
static const char MODS_README[] =
    "Absolver mods folder\r\n"
    "====================\r\n\r\n"
    "Put each mod in its own folder:   Mods\\<ModName>\\<ModName>.pak\r\n"
    "(a .sig file is not needed; the loader creates one next to the pak).\r\n\r\n"
    "Load order is Mods\\loadorder.txt, which the loader creates and keeps up to date. The LAST line wins when two mods change the same file.\r\n"
    "Put a - in front of a name to switch that mod off. LanNative\\mods.txt (written every start) lists conflicts between your mods.\r\n\r\n"
    "Mod paks in Absolver\\Content\\Paks load only in Vanilla starts; in Modded starts the loader mounts only the game's own paks and this folder\r\n"
    "(LanNative\\config.txt: content_paks = all mounts them as well). AbsolverModLauncher.exe --migrate moves them here.\r\n"
    "Start the game with -NoMods to run without any of them.\r\n";
static void ensure_mods_dir(const wchar_t *root) {
    wchar_t mods[MAX_PATH], readme[MAX_PATH];
    swprintf(mods, MAX_PATH, L"%ls\\Mods", root); swprintf(readme, MAX_PATH, L"%ls\\README.txt", mods);
    if (CreateDirectoryW(mods, NULL)) logf_(L"created %ls", mods);
    if (!exists(readme)) {
        HANDLE h = CreateFileW(readme, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, MODS_README, (DWORD)strlen(MODS_README), &w, NULL); CloseHandle(h); }
    }
}
// Moves every non-vanilla .pak (+ its .sig) from Absolver\Content\Paks into Mods\<Name>\ . Same drive, so a rename: nothing is copied or deleted.
// Returns the number of paks moved. Subfolders (LogicMods for UE4SS) are left alone.
static int migrate_foreign_paks(const wchar_t *root) {
    wchar_t paks[MAX_PATH], pat[MAX_PATH]; int moved = 0;
    swprintf(paks, MAX_PATH, L"%ls\\Absolver\\Content\\Paks", root); swprintf(pat, MAX_PATH, L"%ls\\*.pak", paks);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd); if (h == INVALID_HANDLE_VALUE) return 0;
    wchar_t names[64][MAX_PATH]; int n = 0;
    do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !is_vanilla_pak_name(fd.cFileName) && n < 64) wcscpy(names[n++], fd.cFileName); } while (FindNextFileW(h, &fd));
    FindClose(h);
    for (int i = 0; i < n; i++) {                       // ascending name = the order the engine ranks paks in Paks (higher name wins), so loadorder.txt keeps the same winners
        for (int j = i + 1; j < n; j++) if (_wcsicmp(names[j], names[i]) < 0) { wchar_t t[MAX_PATH]; wcscpy(t, names[i]); wcscpy(names[i], names[j]); wcscpy(names[j], t); }
    }
    for (int i = 0; i < n; i++) {
        wchar_t folder[MAX_PATH], dir[MAX_PATH], src[MAX_PATH], dst[MAX_PATH];
        if (!mod_folder_name(names[i], folder, MAX_PATH)) { logf_(L"migrate: cannot name a folder for %ls (skipped)", names[i]); continue; }
        swprintf(dir, MAX_PATH, L"%ls\\Mods\\%ls", root, folder);
        for (int k = 2; exists(dir) && k < 50; k++) swprintf(dir, MAX_PATH, L"%ls\\Mods\\%ls_%d", root, folder, k);
        if (!CreateDirectoryW(dir, NULL)) { logf_(L"migrate: cannot create %ls (error %lu)", dir, GetLastError()); continue; }
        swprintf(src, MAX_PATH, L"%ls\\%ls", paks, names[i]); swprintf(dst, MAX_PATH, L"%ls\\%ls", dir, names[i]);
        if (!MoveFileExW(src, dst, 0)) { logf_(L"migrate: could not move %ls (error %lu; is the game running?)", names[i], GetLastError()); RemoveDirectoryW(dir); continue; }
        wchar_t sigsrc[MAX_PATH], sigdst[MAX_PATH]; wcscpy(sigsrc, src); wcscpy(sigdst, dst);
        size_t a = wcslen(sigsrc), b = wcslen(sigdst); if (a > 4) wcscpy(sigsrc + a - 4, L".sig"); if (b > 4) wcscpy(sigdst + b - 4, L".sig");
        if (exists(sigsrc)) MoveFileExW(sigsrc, sigdst, 0);
        logf_(L"migrate: %ls -> Mods\\%ls\\", names[i], wcsrchr(dir, L'\\') + 1); moved++;
    }
    return moved;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR cmd, int show) {
    (void)inst; (void)prev; (void)cmd; (void)show;
    int argc; wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    wchar_t self[MAX_PATH]; GetModuleFileNameW(NULL, self, MAX_PATH);
    wchar_t dir[MAX_PATH]; wcscpy(dir, self); wchar_t *sl = wcsrchr(dir, L'\\'); if (sl) *sl = 0;

    wchar_t root[MAX_PATH] = L"";
    if (is_game_root(dir)) wcscpy(root, dir);
    else if (!find_in_steam(root)) { fail(L"Could not find the Absolver game folder. Put AbsolverModLauncher.exe in the game's main folder (next to Absolver.exe)."); return 2; }

    wchar_t bin[MAX_PATH], exe[MAX_PATH], appid[MAX_PATH], logdir[MAX_PATH];
    swprintf(bin, MAX_PATH, L"%ls\\%ls", root, REL_BIN);
    swprintf(exe, MAX_PATH, L"%ls\\%ls", bin, GAME_EXE);
    swprintf(appid, MAX_PATH, L"%ls\\steam_appid.txt", bin);
    swprintf(logdir, MAX_PATH, L"%ls\\LanNative", bin);
    CreateDirectoryW(logdir, NULL);
    swprintf(g_log, MAX_PATH, L"%ls\\launcher.log", logdir);
    logf_(L"start: self=%ls root=%ls args=%d", self, root, argc - 1);
    ensure_mods_dir(root);
    if (has_arg(argc, argv, L"--migrate")) {       // tidy up and exit without starting the game (never automatic: Vanilla starts load the paks in Content\Paks)
        logf_(L"migrate: done, %d pak(s) moved", migrate_foreign_paks(root)); return 0;
    }

    if (has_arg(argc, argv, L"--setup")) {
        wchar_t opt[MAX_PATH + 40]; swprintf(opt, MAX_PATH + 40, L"\"%ls\\AbsolverModLauncher.exe\" %%command%%", root);
        copy_to_clipboard(opt);
        logf_(L"setup: launch option copied: %ls", opt);
        wchar_t msg[MAX_PATH + 400];
        swprintf(msg, MAX_PATH + 400, L"The Steam launch option was copied to the clipboard:\n\n%ls\n\nIn Steam: right-click Absolver > Properties > General > Launch Options > paste.\nThen the normal Play button asks whether to start Modded or Vanilla.\nTo remove the launcher, clear that box.", opt);
        MessageBoxW(NULL, msg, L"Absolver Mod Launcher - setup", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    if (!proc_running(L"steam.exe")) { fail(L"Steam is not running. Start Steam first, then run this launcher again."); return 3; }
    load_manifest(root);

    wchar_t choice[MAX_PATH]; swprintf(choice, MAX_PATH, L"%ls\\launch.txt", logdir);
    char saved[32] = ""; int have = 0;
    FILE *cf = _wfopen(choice, L"rb"); if (cf) { have = 1; saved[fread(saved, 1, sizeof saved - 1, cf)] = 0; fclose(cf); saved[strcspn(saved, "\r\n")] = 0; }
    int shift = GetAsyncKeyState(VK_SHIFT) < 0;
    int mode = launch_mode(argc, argv, have ? saved : NULL, shift);
    logf_(L"mode: %ls (launch.txt %hs, Shift %ls)", mode == MODE_VANILLA ? L"vanilla" : mode == MODE_MODDED ? L"modded" : L"ask",
          have ? saved : "absent", shift ? L"held" : L"up");
    if (mode == MODE_ASK) {
        int remember = 0; mode = ask_mode(&remember);
        if (mode == MODE_ASK) { logf_(L"prompt closed without a choice: not starting the game"); return 0; }
        logf_(L"prompt: %ls%ls", mode == MODE_VANILLA ? L"vanilla" : L"modded", remember ? L" (remembered in LanNative\\launch.txt)" : L"");
        if (remember) {
            FILE *wf = _wfopen(choice, L"wb");
            if (wf) { fputs(mode == MODE_VANILLA ? "vanilla\r\n" : "modded\r\n", wf); fclose(wf); } else logf_(L"could not write %ls", choice);
        }
    }
    if (mode == MODE_VANILLA) return start_vanilla(root, bin, self, argc, argv);

    if (!exists(appid)) {   // without it the game exe hands off to Steam, which starts the EAC launcher
        HANDLE h = CreateFileW(appid, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) { fail(L"Could not create steam_appid.txt in the game's Binaries\\Win64 folder (is the game folder read-only?)."); return 4; }
        DWORD w; WriteFile(h, APPID, (DWORD)strlen(APPID), &w, NULL); CloseHandle(h); logf_(L"created steam_appid.txt");
    }
    if (!make_modded(bin)) return 9;               // a Vanilla start parked the loader: brings it back, refuses without it

    // Start through a folder link. After an EasyAntiCheat start Windows can keep "load DLLs from the exe's own folder first" for the
    // game's normal path. A direct start then loads the 2015 ucrtbase.dll that ships beside the game exe, and on Windows versions whose
    // system DLLs need newer exports from it the process ends with 0xC0000139 before any code runs. Windows keeps that state per path
    // spelling, so the same exe started through a junction is not affected. No game file is changed. The link is not used with -NoLink,
    // while <exe>.local exists (a start then would give the link path the same state), or when it cannot be made (not NTFS).
    wchar_t lroot[MAX_PATH], lbin[MAX_PATH], lexe[MAX_PATH], dotlocal[MAX_PATH + 8]; const wchar_t *sexe = exe, *sbin = bin; int linked = 0;
    swprintf(dotlocal, MAX_PATH + 8, L"%ls.local", exe);
    DWORD ln = GetEnvironmentVariableW(L"LOCALAPPDATA", lroot, MAX_PATH), lerr = 0;
    if (has_arg(argc, argv, L"-NoLink")) logf_(L"link: off (-NoLink)");
    else if (exists(dotlocal)) logf_(L"link: not used, %ls.local exists (is the game already running?)", GAME_EXE);
    else if (!ln || ln > MAX_PATH - 100) logf_(L"link: not used, LOCALAPPDATA is not usable");
    else {
        wcscat(lroot, L"\\GleamLoader"); CreateDirectoryW(lroot, NULL); wcscat(lroot, L"\\game");
        swprintf(lbin, MAX_PATH, L"%ls\\%ls", lroot, REL_BIN); swprintf(lexe, MAX_PATH, L"%ls\\%ls", lbin, GAME_EXE);
        if (link_ensure(lroot, root, &lerr) && exists(lexe)) { sexe = lexe; sbin = lbin; linked = 1; logf_(L"link: %ls -> %ls", lroot, root); }
        else logf_(L"link: could not make %ls -> %ls (Windows error %lu); starting from the game folder", lroot, root, lerr);
    }

    wchar_t cl[4096];
    if (build_game_cmdline(cl, 4096, sexe, 1, argc, argv) < 0) { fail(L"Command line too long."); return 5; }
    logf_(L"starting: %ls", cl);
    SetErrorMode(SEM_FAILCRITICALERRORS);   // inherited by the game: a DLL that cannot be loaded ends it with an exit code (reported below) instead of system error boxes
    STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi;
    if (!CreateProcessW(sexe, cl, NULL, NULL, FALSE, 0, NULL, sbin, &si, &pi)) {
        wchar_t m[200]; swprintf(m, 200, L"Could not start the game (Windows error %lu).", GetLastError()); fail(m); return 6;
    }
    DWORD t0 = GetTickCount();
    WaitForSingleObject(pi.hProcess, INFINITE);   // stay alive so Steam Cloud / playtime see a normal session
    DWORD code = 0; GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    DWORD secs = (GetTickCount() - t0) / 1000;
    logf_(L"game exited: code 0x%08lX after %lu s", code, secs);
    if (linked && RemoveDirectoryW(lroot)) logf_(L"link: removed");   // the link exists only while the game runs; this removes the link, not the game folder
    if (secs < 10 && code != 0) {
        wchar_t m[900]; swprintf(m, 900, L"The game closed after %lu seconds (exit code 0x%08lX).\n\nSee LanNative\\launcher.log and LanNative\\lannative.log in the game's Binaries\\Win64 folder. Try starting with -NoMods.%ls", secs, code,
            code != 0xC0000139 ? L"" : linked ? L"\n\n0xC0000139: Windows could not load a DLL the game needs." :
            L"\n\n0xC0000139: Windows loaded the old runtime DLL beside the game exe. The launcher normally avoids this by starting the game through a folder link, which was not used this time (launcher.log says why).");
        MessageBoxW(NULL, m, L"Absolver Mod Launcher", MB_OK | MB_ICONWARNING);
    }
    return 0;
}
