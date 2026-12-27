/* Setting the game up: when there's no game beside the program (boot.c),
 * a small window asks for the player's copy of it, a disc image (ISO, RVZ,
 * WBFS and the rest), and extracts it into an S2LE01 folder beside the
 * program, as the game is read from there: its files in S2LE01\disc and
 * main.dol in S2LE01\sys. The extracting is done by decomp-toolkit
 * (tools\dtk.exe beside the program, "dtk disc extract"), which reads all
 * those formats; the disc must be the game's (USA), checked before it is
 * extracted and its main.dol after (disc_verify.h). What it says is in
 * Windows' language where the port has it (tr.c). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "disc_verify.h"
#include "game.h"
#include "tr.h"

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
/* Today's buttons, not Windows 95's (common controls 6). */
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

enum { ID_CHOOSE = 1, ID_QUIT };

static const char kNoDtk[] =
    "Couldn't start tools\\dtk.exe, which reads disc images: it should be in the tools folder beside the program.";
static const char kUnreadable[] =
    "That file couldn't be read as a disc image. Choose a disc image of " GAME_NAME " (USA): an ISO, RVZ, WBFS or the like.";
static const char kChoose[] =
    "Choose your copy of the game, a disc image of " GAME_FULL_NAME " (USA): an ISO, RVZ, WBFS or the like.";

static HWND sWindow, sText, sChoose, sQuit;
static HFONT sFont;
static char sDir[MAX_PATH]; /* the program's folder */
static int sDone;           /* 1 set up, -1 quit */

static int sDpi = 96;
#define S(v) MulDiv(v, sDpi, 96)

/* s in the system's language. */
static const char* say(const char* s) { return tr_in(g_system_language, s); }

/* UTF-8 text as Windows takes it; good until the fourth call after. */
static const wchar_t* wide(const char* s) {
    static wchar_t bufs[4][DISC_MSG + 512];
    static int at;
    wchar_t* w = bufs[at = (at + 1) % 4];
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, w, DISC_MSG + 512)) w[0] = 0;
    return w;
}

/* The words above the buttons, the window made as tall as they need. */
static void set_text(const char* s) {
    const wchar_t* w = wide(s);
    RECT t = {0, 0, S(440), 0}, r, c;
    HDC dc = GetDC(sText);
    HGDIOBJ old = SelectObject(dc, sFont);
    int h;
    DrawTextW(dc, w, -1, &t, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(sText, dc);
    h = t.bottom > S(80) ? t.bottom : S(80);
    GetWindowRect(sWindow, &r);
    GetClientRect(sWindow, &c);
    SetWindowPos(sWindow, NULL, 0, 0, r.right - r.left, r.bottom - r.top - c.bottom + h + S(110), SWP_NOMOVE | SWP_NOZORDER);
    SetWindowPos(sText, NULL, S(20), S(20), S(440), h, SWP_NOZORDER);
    SetWindowPos(sChoose, NULL, S(20), h + S(50), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    SetWindowPos(sQuit, NULL, S(340), h + S(50), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    SetWindowTextW(sText, w);
    InvalidateRect(sWindow, NULL, TRUE);
}

/* Two lines: what's being done and how long it takes. */
static void set_step(const char* what, const char* time) {
    char s[512];
    snprintf(s, sizeof(s), "%s\r\n%s", say(what), say(time));
    set_text(s);
}

static void find_language(void) {
    static const struct {
        int id;
        const char* code;
    } kIds[] = {{LANG_JAPANESE, "ja"}, {LANG_FRENCH, "fr"}, {LANG_GERMAN, "de"}, {LANG_ITALIAN, "it"}, {LANG_SPANISH, "es"}};
    const char* code = getenv("RECOMP_SYSTEM_LANGUAGE"); /* for tests */
    int i, id = PRIMARYLANGID(GetUserDefaultUILanguage());
    for (i = 0; !(code && *code) && i < 5; i++) {
        if (kIds[i].id == id) code = kIds[i].code;
    }
    g_system_language = tr_language_of(code);
}

/* Deletes a folder and everything in it. */
static void remove_tree(const char* path) {
    char from[MAX_PATH + 2];
    SHFILEOPSTRUCTA op;
    memset(from, 0, sizeof(from));
    snprintf(from, MAX_PATH, "%s", path);
    memset(&op, 0, sizeof(op));
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NO_UI;
    SHFileOperationA(&op);
}

/* Runs dtk to extract image into out, the window kept answering meanwhile;
 * returns its exit code (-1 if it couldn't start). */
static int extract(const char* image, const char* out) {
    char cmd[3 * MAX_PATH], dtk[MAX_PATH];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    DWORD code = (DWORD)-1;
    snprintf(dtk, sizeof(dtk), "%s\\tools\\dtk.exe", sDir);
    snprintf(cmd, sizeof(cmd), "\"%s\" disc extract -q \"%s\" \"%s\"", dtk, image, out);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessA(dtk, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) return -1;
    while (MsgWaitForMultipleObjects(1, &pi.hProcess, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
        MSG m;
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
    }
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
}

/* Runs "dtk disc <args> <image>" and collects what it prints into out, the
 * window kept answering meanwhile. Returns dtk's exit code, -1 if it
 * couldn't start. */
static int run_dtk(const char* args, const char* image, char* out, size_t cap) {
    char cmd[3 * MAX_PATH], dtk[MAX_PATH];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE rd, wr;
    DWORD code = (DWORD)-1, got, avail;
    size_t len = 0;
    int running = 1;
    out[0] = '\0';
    snprintf(dtk, sizeof(dtk), "%s\\tools\\dtk.exe", sDir);
    snprintf(cmd, sizeof(cmd), "\"%s\" disc %s \"%s\"", dtk, args, image);
    if (!CreatePipe(&rd, &wr, &sa, 0)) return -1;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = si.hStdError = wr;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    if (!CreateProcessA(dtk, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(rd);
        CloseHandle(wr);
        return -1;
    }
    CloseHandle(wr);
    while (running) {
        MSG m;
        running = MsgWaitForMultipleObjects(1, &pi.hProcess, FALSE, 50, QS_ALLINPUT) != WAIT_OBJECT_0;
        while (PeekNamedPipe(rd, NULL, 0, NULL, &avail, NULL) && avail) {
            char buf[4096];
            if (!ReadFile(rd, buf, avail < sizeof(buf) ? avail : sizeof(buf), &got, NULL) || !got) break;
            if (len + got >= cap) { /* the results are printed last */
                memmove(out, out + got, len - got);
                len -= got;
            }
            memcpy(out + len, buf, got);
            out[len += got] = '\0';
        }
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
    }
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(rd);
    return (int)code;
}

/* The image file's bytes, for disc_check_file. */
static int file_read(void* user, uint64_t offset, void* out, size_t len) {
    FILE* f = (FILE*)user;
    return _fseeki64(f, (long long)offset, SEEK_SET) == 0 && fread(out, 1, len, f) == len;
}

/* Copied part way, or an NKit ISO (disc_verify.h): dtk extracts an ISO
 * cut short as if it were whole, the files past the cut left empty. */
static int check_file(const char* image, char* why, size_t n) {
    FILE* f = fopen(image, "rb");
    long long size;
    disc_result r = DISC_OK;
    if (!f) return 1; /* dtk says why */
    if (_fseeki64(f, 0, SEEK_END) == 0 && (size = _ftelli64(f)) >= 0)
        r = disc_check_file(file_read, f, (uint64_t)size, why, n);
    fclose(f);
    return r == DISC_OK;
}

/* Whether to go on with the image: why says what's wrong if not, and is
 * empty if the player chose not to. */
static int check_image(HWND w, const char* image, char* why, size_t n) {
    static char out[16384];
    why[0] = '\0';
    if (!check_file(image, why, n)) return 0;
    if (run_dtk("info", image, out, sizeof(out)) == -1) {
        snprintf(why, n, "%s", say(kNoDtk));
        return 0;
    }
    if (disc_check_info(out, why, n) != DISC_OK) return 0;
    set_step("Checking your disc image...", "This takes up to a minute.");
    run_dtk("verify", image, out, sizeof(out));
    if (disc_is_original(out)) return 1;
    return MessageBoxW(w,
                       wide(say("This disc image isn't an exact copy of the original disc.\n\n"
                                "WBFS and scrubbed copies leave out the disc's padding, and those play normally. A modded or "
                                "damaged copy may not.\n\nUse it anyway?")),
                       L"PokePark", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

/* Whether the extracted main.dol at path is the one recompiled. */
static int check_dol(const char* path, char* why, size_t n) {
    FILE* f = fopen(path, "rb");
    uint8_t* dol = NULL;
    long len = 0;
    disc_result r = DISC_UNREADABLE;
    if (f && fseek(f, 0, SEEK_END) == 0 && (len = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0 &&
        (dol = (uint8_t*)malloc((size_t)len)) != NULL && fread(dol, 1, (size_t)len, f) == (size_t)len) {
        r = disc_check_dol(dol, (size_t)len, why, n);
    } else {
        snprintf(why, n, "%s", say("The disc image's game code couldn't be read. Is the file complete?"));
    }
    free(dol);
    if (f) fclose(f);
    return r == DISC_OK;
}

/* Whether the extracted disc at dir is the game: its ID, GAME_ID, opens
 * sys\boot.bin. */
static int is_game(const char* dir) {
    char path[MAX_PATH], id[6];
    FILE* f;
    int ok;
    snprintf(path, sizeof(path), "%s\\sys\\boot.bin", dir);
    if (!(f = fopen(path, "rb"))) return 0;
    ok = fread(id, 1, 6, f) == 6 && !memcmp(id, GAME_ID, 6);
    fclose(f);
    return ok;
}

static void import(HWND w) {
    char image[MAX_PATH] = "", game[MAX_PATH], disc[MAX_PATH], sys[MAX_PATH], from[MAX_PATH], to[MAX_PATH];
    char why[DISC_MSG];
    wchar_t picked[MAX_PATH] = L"";
    BOOL lossy = FALSE;
    OPENFILENAMEW ofn;
    int code;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = w;
    ofn.lpstrFilter = L"ISO, RVZ, WBFS, ... (*.iso;*.rvz;*.wia;*.wbfs;*.ciso;*.gcz;*.nfs)\0*.iso;*.rvz;*.wia;*.wbfs;*.ciso;*.gcz;*.nfs\0"
                      L"*.*\0*.*\0";
    ofn.lpstrFile = picked;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = wide(say("Choose your copy of " GAME_NAME));
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (!GetOpenFileNameW(&ofn)) return;
    /* A name this system's code page hasn't, as a Japanese one elsewhere:
     * its short (8.3) name. */
    WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, picked, -1, image, sizeof(image), NULL, &lossy);
    if (lossy) {
        wchar_t brief[MAX_PATH];
        DWORD got = GetShortPathNameW(picked, brief, MAX_PATH);
        if (got && got < MAX_PATH) WideCharToMultiByte(CP_ACP, 0, brief, -1, image, sizeof(image), NULL, NULL);
    }
    EnableWindow(sChoose, FALSE);
    set_text(say("Checking your disc image..."));
    if (!check_image(w, image, why, sizeof(why))) {
        EnableWindow(sChoose, TRUE);
        set_text(why[0] ? why : say(kChoose));
        return;
    }
    snprintf(game, sizeof(game), "%s\\" GAME_ID, sDir);
    snprintf(disc, sizeof(disc), "%s\\disc", game);
    snprintf(sys, sizeof(sys), "%s\\sys", game);
    remove_tree(disc); /* what an earlier try left */
    CreateDirectoryA(game, NULL);
    set_step("Setting the game up from your disc image...", "This takes a minute or two.");
    code = extract(image, disc);
    if (code != 0 || !is_game(disc)) {
        remove_tree(disc);
        EnableWindow(sChoose, TRUE);
        set_text(say(code == -1 ? kNoDtk : code != 0 ? kUnreadable : kChoose));
        return;
    }
    /* main.dol where the game is looked for, as in the source tree. */
    CreateDirectoryA(sys, NULL);
    snprintf(from, sizeof(from), "%s\\sys\\main.dol", disc);
    if (!check_dol(from, why, sizeof(why))) {
        remove_tree(disc);
        EnableWindow(sChoose, TRUE);
        set_text(why);
        return;
    }
    snprintf(to, sizeof(to), "%s\\main.dol", sys);
    if (!CopyFileA(from, to, FALSE)) {
        EnableWindow(sChoose, TRUE);
        set_text(say("The disc image was read, but main.dol couldn't be copied. Is the folder read-only?"));
        return;
    }
    sDone = 1;
}

static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wp) == ID_CHOOSE) import(w);
        if (LOWORD(wp) == ID_QUIT) sDone = -1;
        return 0;
    case WM_CLOSE: sDone = -1; return 0;
    case WM_CTLCOLORSTATIC: SetBkMode((HDC)wp, TRANSPARENT); return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    return DefWindowProcA(w, msg, wp, lp);
}

/* sDir: the program's folder. */
static int program_dir(void) {
    char* slash;
    if (!GetModuleFileNameA(NULL, sDir, sizeof(sDir))) return 0;
    if ((slash = strrchr(sDir, '\\')) != NULL) *slash = '\0';
    return 1;
}

/* A line RecompLauncher's set-up step shows: how far along (0 to 1), and what. */
static void progress(double done, const char* text) {
    printf("progress %.2f %s\n", done, text);
    fflush(stdout);
}

static int fail(const char* why) {
    printf("%s\n", why);
    fflush(stdout);
    return 0;
}

/* The window's set-up (import above) from a disc image a launcher passes in
 * (--game, RecompLauncher), with no window: it prints progress lines and
 * what went wrong, and returns 1 with main.dol's path once the game is set
 * up. The checks are the same, except that the exact-copy question is left
 * out, as nobody is there to ask: main.dol is still checked against the
 * recompiled one. All in English, as the launcher is (g_system_language is
 * left unset). */
int import_image(const char* image, char* mainDol, size_t n) {
    char game[MAX_PATH], disc[MAX_PATH], sys[MAX_PATH], from[MAX_PATH], to[MAX_PATH], why[DISC_MSG];
    static char info[16384];
    int code;
    if (!program_dir()) return fail("Couldn't find the program's folder.");
    progress(0.02, "Checking your disc image");
    why[0] = '\0';
    if (!check_file(image, why, sizeof(why))) return fail(why);
    if (run_dtk("info", image, info, sizeof(info)) == -1) {
        return fail(kNoDtk);
    }
    if (disc_check_info(info, why, sizeof(why)) != DISC_OK) return fail(why);
    snprintf(game, sizeof(game), "%s\\" GAME_ID, sDir);
    snprintf(disc, sizeof(disc), "%s\\disc", game);
    snprintf(sys, sizeof(sys), "%s\\sys", game);
    remove_tree(disc); /* what an earlier try left */
    CreateDirectoryA(game, NULL);
    progress(0.10, "Setting the game up from your disc image");
    code = extract(image, disc);
    if (code != 0 || !is_game(disc)) {
        remove_tree(disc);
        return fail(code != 0 ? "That file couldn't be read as a disc image."
                              : "That disc isn't " GAME_FULL_NAME " (USA, " GAME_ID ").");
    }
    progress(0.90, "Checking the game's code");
    CreateDirectoryA(sys, NULL);
    snprintf(from, sizeof(from), "%s\\sys\\main.dol", disc);
    if (!check_dol(from, why, sizeof(why))) {
        remove_tree(disc);
        return fail(why);
    }
    snprintf(to, sizeof(to), "%s\\main.dol", sys);
    if (!CopyFileA(from, to, FALSE)) return fail("The disc image was read, but main.dol couldn't be copied.");
    progress(1.0, "The game is set up");
    snprintf(mainDol, n, "%s", to);
    return 1;
}

int import_game(char* mainDol, size_t n) {
    WNDCLASSA wc;
    HWND w;
    RECT r = {0, 0, 480, 190};
    NONCLIENTMETRICSA ncm;
    MSG m;
    if (!program_dir()) return 0;
    find_language();
    SetProcessDPIAware();
    sDpi = GetDeviceCaps(GetDC(NULL), LOGPIXELSY);
    r.right = S(r.right);
    r.bottom = S(r.bottom);
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.lpszClassName = "PokeParkImport";
    RegisterClassA(&wc);
    AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);
    w = CreateWindowA(wc.lpszClassName, "PokePark", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, CW_USEDEFAULT,
                      CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    if (!w) return 0;
    sWindow = w;
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    sFont = CreateFontIndirectA(&ncm.lfMessageFont);
    sText = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOPREFIX, S(20), S(20), S(440), S(80), w, NULL,
                          wc.hInstance, NULL);
    sChoose = CreateWindowW(L"BUTTON", wide(say("Choose game file...")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                            S(20), S(130), S(200), S(36), w, (HMENU)ID_CHOOSE, wc.hInstance, NULL);
    sQuit = CreateWindowW(L"BUTTON", wide(say("Quit")), WS_CHILD | WS_VISIBLE | WS_TABSTOP, S(340), S(130), S(120), S(36), w,
                          (HMENU)ID_QUIT, wc.hInstance, NULL);
    SendMessageA(sText, WM_SETFONT, (WPARAM)sFont, TRUE);
    SendMessageA(sChoose, WM_SETFONT, (WPARAM)sFont, TRUE);
    SendMessageA(sQuit, WM_SETFONT, (WPARAM)sFont, TRUE);
    set_text(say(GAME_NAME " isn't set up yet. Choose your copy of the game, a disc image of "
                 GAME_FULL_NAME " (USA): an ISO, RVZ, WBFS or the like."));
    ShowWindow(w, SW_SHOW);
    SetFocus(sChoose);
    while (!sDone && GetMessageA(&m, NULL, 0, 0) > 0) {
        if (IsDialogMessageA(w, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    DestroyWindow(w);
    DeleteObject(sFont);
    if (sDone != 1) return 0;
    snprintf(mainDol, n, "%s\\" GAME_ID "\\sys\\main.dol", sDir);
    return 1;
}
