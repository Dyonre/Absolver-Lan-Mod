#include <stdio.h>
#include "args.h"
#include "link.h"
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
static void cmdx(const wchar_t *expect, int noeac, int argc, wchar_t **argv) {
    wchar_t buf[512]; int n = build_game_cmdline(buf, 512, L"C:\\g\\Shipping.exe", noeac, argc, argv);
    if (n < 0 || wcscmp(buf, expect)) { wprintf(L"FAIL: got [%ls] want [%ls]\n", buf, expect); fails++; }
}
#define cmd(expect, argc, argv) cmdx(expect, 1, argc, argv)   /* modded start: -NoEAC added */
int main(void) {
    CHECK(is_steam_command_path(L"<game>\\Absolver.exe"));
    CHECK(is_steam_command_path(L"\"C:\\x\\absolver.EXE\""));
    CHECK(is_steam_command_path(L"Absolver.exe"));
    CHECK(!is_steam_command_path(L"C:\\x\\NotAbsolver.exe"));
    CHECK(!is_steam_command_path(L"Absolver-Win64-Shipping.exe"));
    CHECK(!is_steam_command_path(L"-NoMods"));
    wchar_t *a1[] = { L"l.exe" };                                        cmd(L"\"C:\\g\\Shipping.exe\" -NoEAC", 1, a1);
    wchar_t *a2[] = { L"l.exe", L"C:\\s\\Absolver.exe", L"-windowed" };  cmd(L"\"C:\\g\\Shipping.exe\" -NoEAC -windowed", 3, a2);
    wchar_t *a3[] = { L"l.exe", L"-NoEAC", L"-NoMods" };                 cmd(L"\"C:\\g\\Shipping.exe\" -NoEAC -NoMods", 3, a3);
    wchar_t *a4[] = { L"l.exe", L"-windowed", L"C:\\s\\Absolver.exe" };  cmd(L"\"C:\\g\\Shipping.exe\" -NoEAC -windowed C:\\s\\Absolver.exe", 3, a4);  /* only argv[1] is %command% */
    wchar_t *a5[] = { L"l.exe", L"--setup", L"a b" };                    cmd(L"\"C:\\g\\Shipping.exe\" -NoEAC \"a b\"", 3, a5);
    /* vanilla: no -NoEAC added, a user -NoEAC and the mode flags dropped */
    wchar_t *v1[] = { L"l.exe", L"C:\\s\\Absolver.exe", L"-NoEAC", L"-Vanilla", L"-windowed" };  cmdx(L"\"C:\\g\\Shipping.exe\" -windowed", 0, 5, v1);
    wchar_t *v2[] = { L"l.exe", L"-Modded" };                            cmd(L"\"C:\\g\\Shipping.exe\" -NoEAC", 2, v2);
    CHECK(launch_mode(1, a1, NULL, 0) == MODE_ASK);
    CHECK(launch_mode(1, a1, "vanilla\r\n", 0) == MODE_VANILLA); CHECK(launch_mode(1, a1, "Modded", 0) == MODE_MODDED);
    CHECK(launch_mode(1, a1, "modded", 1) == MODE_ASK);            /* Shift asks again */
    CHECK(launch_mode(1, a1, "", 0) == MODE_ASK); CHECK(launch_mode(1, a1, "ask", 0) == MODE_ASK);
    CHECK(launch_mode(5, v1, "modded", 1) == MODE_VANILLA);        /* the command line wins over Shift and the saved choice */
    CHECK(launch_mode(2, v2, "vanilla", 0) == MODE_MODDED);
    wchar_t tiny[10]; CHECK(build_game_cmdline(tiny, 10, L"C:\\g\\Shipping.exe", 1, 1, a1) < 0);
    CHECK(has_arg(3, a3, L"-nomods")); CHECK(!has_arg(2, a3, L"-nomods"));
    CHECK(is_vanilla_pak_name(L"pakchunk0-WindowsNoEditor.pak")); CHECK(is_vanilla_pak_name(L"PAKCHUNK2-windowsnoeditor.sig"));
    CHECK(!is_vanilla_pak_name(L"pakchunk3-HarderDownfall1.5.3.pak")); CHECK(!is_vanilla_pak_name(L"pakchunk3-WindowsNoEditor.pak"));
    CHECK(!is_vanilla_pak_name(L"zzzProxyMod.pak")); CHECK(!is_vanilla_pak_name(L"pakchunk0-WindowsNoEditor.pak.bak"));
    wchar_t nm[64];
    CHECK(mod_folder_name(L"zzzProxyMod.pak", nm, 64) && !wcscmp(nm, L"ProxyMod"));
    CHECK(mod_folder_name(L"pakchunk3-HarderDownfall1.5.3.pak", nm, 64) && !wcscmp(nm, L"pakchunk3-HarderDownfall1.5.3"));
    CHECK(mod_folder_name(L"zzzOtherModV1.1.pak", nm, 64) && !wcscmp(nm, L"OtherModV1.1"));
    CHECK(mod_folder_name(L"zzz.pak", nm, 64) && !wcscmp(nm, L"zzz"));          /* "zzz" alone keeps its name */
    CHECK(mod_folder_name(L"a:b*c.pak", nm, 64) && !wcscmp(nm, L"a_b_c"));
    CHECK(!mod_folder_name(L".pak", nm, 64)); CHECK(!mod_folder_name(L"toolong.pak", nm, 4));
    CHECK(mod_folder_name(L"ends.dots...pak", nm, 64) && !wcscmp(nm, L"ends.dots"));
    /* stock DLLs come from the game's own file list; anything else in Binaries\Win64 is a mod DLL */
    const char *man = "Engine/Binaries/Win64/version.dll\t2019\r\nAbsolver/Binaries/Win64/ucrtbase.dll\t2018-08-03\r\nAbsolver/Binaries/Win64/UCRT/xinput1_3.dll\t2018\n"
                      "Absolver/Binaries/Win64/XAudio2_7.dll\t2018";
    CHECK(manifest_lists_bin(man, L"ucrtbase.dll")); CHECK(manifest_lists_bin(man, L"UCRTBASE.DLL")); CHECK(manifest_lists_bin(man, L"XAudio2_7.dll"));
    CHECK(!manifest_lists_bin(man, L"version.dll"));               /* only in Engine\, not beside the game exe */
    CHECK(!manifest_lists_bin(man, L"xinput1_3.dll"));             /* only in a subfolder */
    CHECK(!manifest_lists_bin(man, L"ucrtbase"));                  /* whole name only */
    CHECK(!manifest_lists_bin(man, L"dwmapi.dll")); CHECK(!manifest_lists_bin("", L"ucrtbase.dll")); CHECK(!manifest_lists_bin(NULL, L"ucrtbase.dll"));
    wchar_t *n1[] = { L"l.exe", L"-NoLink", L"-windowed" };              cmd(L"\"C:\\g\\Shipping.exe\" -NoEAC -windowed", 3, n1);
    /* folder link: create, reuse, repoint, and never touch something that is not a link */
    wchar_t tmp[MAX_PATH], base[MAX_PATH], a[MAX_PATH], b[MAX_PATH], l[MAX_PATH], f[MAX_PATH]; DWORD e = 0;
    GetTempPathW(MAX_PATH, tmp); swprintf(base, MAX_PATH, L"%lslauncher_test_%lu", tmp, GetCurrentProcessId());
    swprintf(a, MAX_PATH, L"%ls\\a", base); swprintf(b, MAX_PATH, L"%ls\\b", base); swprintf(l, MAX_PATH, L"%ls\\link", base);
    CHECK(CreateDirectoryW(base, NULL) && CreateDirectoryW(a, NULL) && CreateDirectoryW(b, NULL));
    swprintf(f, MAX_PATH, L"%ls\\in_a.txt", a); HANDLE h = CreateFileW(f, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL); CHECK(h != INVALID_HANDLE_VALUE); CloseHandle(h);
    CHECK(link_ensure(l, a, &e) && link_same_dir(l, a));                              /* created */
    swprintf(f, MAX_PATH, L"%ls\\in_a.txt", l); CHECK(GetFileAttributesW(f) != INVALID_FILE_ATTRIBUTES);   /* a's file is visible through it */
    CHECK(link_ensure(l, a, &e) && link_same_dir(l, a));                              /* reused */
    CHECK(link_ensure(l, b, &e) && link_same_dir(l, b) && !link_same_dir(l, a));      /* repointed */
    swprintf(f, MAX_PATH, L"%ls\\in_a.txt", a); CHECK(GetFileAttributesW(f) != INVALID_FILE_ATTRIBUTES);   /* repointing deleted nothing in a */
    CHECK(!link_ensure(a, b, &e) && e == ERROR_ALREADY_EXISTS && GetFileAttributesW(f) != INVALID_FILE_ATTRIBUTES);   /* a real folder is refused and kept */
    CHECK(!link_ensure(f, b, &e));                                                    /* so is a file */
    CHECK(RemoveDirectoryW(l) && GetFileAttributesW(b) != INVALID_FILE_ATTRIBUTES);   /* removing the link keeps its target */
    DeleteFileW(f); RemoveDirectoryW(a); RemoveDirectoryW(b); RemoveDirectoryW(base);
    printf(fails ? "FAILED %d\n" : "all launcher checks passed\n", fails);
    return fails != 0;
}
