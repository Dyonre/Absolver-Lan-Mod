// Folder link (NTFS junction) for AbsolverModLauncher: a second path that opens the game folder. Tested by test.c.
#pragma once
#include <windows.h>
#include <winioctl.h>
#include <wchar.h>

// True if both paths open the same directory.
static int link_same_dir(const wchar_t *a, const wchar_t *b) {
    DWORD share = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    HANDLE ha = CreateFileW(a, 0, share, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    HANDLE hb = CreateFileW(b, 0, share, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    BY_HANDLE_FILE_INFORMATION ia, ib;
    int same = ha != INVALID_HANDLE_VALUE && hb != INVALID_HANDLE_VALUE && GetFileInformationByHandle(ha, &ia) && GetFileInformationByHandle(hb, &ib)
        && ia.dwVolumeSerialNumber == ib.dwVolumeSerialNumber && ia.nFileIndexHigh == ib.nFileIndexHigh && ia.nFileIndexLow == ib.nFileIndexLow;
    if (ha != INVALID_HANDLE_VALUE) CloseHandle(ha);
    if (hb != INVALID_HANDLE_VALUE) CloseHandle(hb);
    return same;
}

// Makes `link` a junction to the directory `target` (absolute path, no trailing backslash). Returns 1 when `link` opens `target`,
// else 0 with the Windows error in *err. A junction that points somewhere else is replaced. Anything else at that path (a real
// folder, a file) is left alone. RemoveDirectoryW never deletes contents: on a junction it removes the link only.
static int link_ensure(const wchar_t *link, const wchar_t *target, DWORD *err) {
    *err = 0;
    DWORD at = GetFileAttributesW(link);
    if (at != INVALID_FILE_ATTRIBUTES) {
        if (link_same_dir(link, target)) return 1;
        if (!(at & FILE_ATTRIBUTE_DIRECTORY) || !(at & FILE_ATTRIBUTE_REPARSE_POINT)) { *err = ERROR_ALREADY_EXISTS; return 0; }
        if (!RemoveDirectoryW(link)) { *err = GetLastError(); return 0; }
    }
    size_t tn = wcslen(target);
    if (tn < 3 || tn >= MAX_PATH || target[1] != L':') { *err = ERROR_BAD_PATHNAME; return 0; }   // a drive path; network shares cannot be junction targets
    if (!CreateDirectoryW(link, NULL)) { *err = GetLastError(); return 0; }
    // Mount-point reparse data: substitute name "\??\<target>", then print name "<target>", each NUL-terminated.
    struct { DWORD tag; WORD len, reserved, sub_off, sub_len, print_off, print_len; wchar_t names[2 * MAX_PATH + 8]; } r;
    memset(&r, 0, sizeof r); r.tag = IO_REPARSE_TAG_MOUNT_POINT;
    int sn = swprintf(r.names, MAX_PATH + 8, L"\\??\\%ls", target);
    wcscpy(r.names + sn + 1, target);
    r.sub_len = (WORD)(sn * 2); r.print_off = (WORD)((sn + 1) * 2); r.print_len = (WORD)(tn * 2);
    r.len = (WORD)(8 + r.sub_len + 2 + r.print_len + 2);
    HANDLE h = CreateFileW(link, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    DWORD got = 0; BOOL ok = h != INVALID_HANDLE_VALUE && DeviceIoControl(h, FSCTL_SET_REPARSE_POINT, &r, r.len + 8, NULL, 0, &got, NULL);
    if (!ok) *err = GetLastError();
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    if (ok && link_same_dir(link, target)) return 1;
    if (!*err) *err = ERROR_INVALID_REPARSE_DATA;
    RemoveDirectoryW(link);   // the empty folder or link made above
    return 0;
}
