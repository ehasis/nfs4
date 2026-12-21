/* Test of the paths outside Windows (spec R10a T05, D15/D16): the translation of the game's Windows paths to the
   system's (src/platform/sdl_file.c sdlf_path: '\', the drive letter, the case of the names) as the platform's file calls,
   the ini files and the game's C library use it, the paths given back to the game with '\', and the text mode of
   nfs4_fopen. Linux only (on Windows the path is the identity, and test_sdl_file.sh compares the platform with
   Win32). Run by tools/test_sdl_path.sh in build/unit/sdl_path/work, on a tree of the ext4 of the system (the case
   of the names must count): one line per check, the last one says how many failed. */
#ifndef _WIN32
#define _GNU_SOURCE
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "plat_sys.h"
#include "sdl_plat.h"

FILE *nfs4_fopen(const char *name, const char *mode);
int nfs4_access(const char *path, int mode);
int nfs4_mkdir(const char *path);
int nfs4_unlink(const char *path);
char *nfs4_getcwd(char *buf, size_t size);
int nfs4_chmod(const char *path, int mode);

/* what the platform's files need from the rest of the build: the per-thread error and the log */
static unsigned int g_err;
void sdlt_set_last_error(unsigned int err) { g_err = err; }
unsigned int sdlt_get_last_error(void) { return g_err; }
static char g_log[512];
void sdlp_log(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(g_log, sizeof(g_log), fmt, ap);
    va_end(ap);
}

static int g_checks, g_fail;

static void check(int ok, const char *what, const char *got)
{
    g_checks++;
    if (!ok)
        g_fail++;
    printf("%s %s%s%s\n", ok ? "ok  " : "FAIL", what, got != NULL ? ": " : "", got != NULL ? got : "");
}

static void path_is(const char *game, const char *want)
{
    char *p = sdlf_path(game), what[300];

    snprintf(what, sizeof(what), "sdlf_path(%s) = %s", game, want);
    check(p != NULL && strcmp(p, want) == 0, what, p != NULL && strcmp(p, want) != 0 ? p : NULL);
    sdlf_path_free(p);
}

static void put(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");

    if (f != NULL) {
        fputs(text, f);
        fclose(f);
    }
}

static long long file_size(const char *path)
{
    struct stat st;

    return stat(path, &st) == 0 ? (long long)st.st_size : -1;
}

int main(void)
{
    char buf[800], cwd[600], *p;
    unsigned int n, got;
    void *h;
    unsigned char wfd[0x140];
    FILE *f;

    setvbuf(stdout, NULL, _IONBF, 0);
    /* the tree: names in mixed case, as a Windows installation copied to ext4 */
    mkdir("Data", 0777);
    mkdir("Data/Menus", 0777);
    mkdir("amb", 0777);
    put("Data/Menus/Main.MNU", "menu");
    put("Data/Cfg.ini", "[Sect]\r\nkey=value\r\n");
    put("amb/File.txt", "1");
    put("amb/FILE.TXT", "2");

    /* the translation */
    path_is("Data\\Menus\\Main.MNU", "Data/Menus/Main.MNU");
    path_is("DATA\\menus\\main.mnu", "Data/Menus/Main.MNU");
    path_is("data/MENUS\\Main.mnu", "Data/Menus/Main.MNU");
    path_is("C:DATA\\MENUS\\MAIN.MNU", "Data/Menus/Main.MNU");
    path_is(".\\data\\..\\DATA\\menus", "./Data/../Data/Menus");
    path_is("DATA\\", "Data/");
    path_is("data\\menus\\New.txt", "Data/Menus/New.txt");
    path_is("nodir\\x.TXT", "nodir/x.TXT");
    path_is("data\\nodir\\x.TXT", "Data/nodir/x.TXT");
    g_log[0] = 0;
    p = sdlf_path("AMB\\file.TXT");
    check(p != NULL && (strcmp(p, "amb/File.txt") == 0 || strcmp(p, "amb/FILE.TXT") == 0),
          "ambiguous: one of the two names", p);
    check(strstr(g_log, "differs only in case") != NULL, "ambiguous: logged", g_log);
    sdlf_path_free(p);

    /* an absolute path: the current folder as the game gets it ('\' between the names) */
    n = sdlf_GetCurrentDirectoryA(sizeof(cwd), cwd);
    check(n > 0 && strchr(cwd, '/') == NULL && cwd[0] == '\\', "GetCurrentDirectoryA: '\\' between the names", cwd);
    snprintf(buf, sizeof(buf), "%s\\DATA\\MENUS\\MAIN.MNU", cwd);
    p = sdlf_path(buf);
    check(p != NULL && p[0] == '/' && strstr(p, "/Data/Menus/Main.MNU") != NULL, "absolute path from the game", p);
    sdlf_path_free(p);
    n = sdlf_GetModuleFileNameA(NULL, buf, sizeof(buf));
    check(n > 0 && strchr(buf, '/') == NULL, "GetModuleFileNameA: '\\' between the names", buf);
    n = sdlf_GetFullPathNameA("data\\menus\\main.mnu", sizeof(buf), buf, NULL);
    check(n > 0 && strchr(buf, '/') == NULL, "GetFullPathNameA: '\\' between the names", buf);
    p = sdlf_path(buf);
    check(p != NULL && strstr(p, "/Data/Menus/Main.MNU") != NULL, "GetFullPathNameA back to the system", p);
    sdlf_path_free(p);

    /* the platform's files */
    h = sdlf_CreateFileA("DATA\\MENUS\\MAIN.MNU", 0x80000000u, 1, NULL, 3, 0, NULL);
    memset(buf, 0, sizeof(buf));
    got = 0;
    check(h != (void *)-1 && sdlf_ReadFile(h, buf, 100, &got, NULL) && got == 4 && memcmp(buf, "menu", 4) == 0,
          "CreateFileA/ReadFile with another case", NULL);
    if (h != (void *)-1)
        sdlf_CloseHandle(h);
    h = sdlf_CreateFileA("data\\menus\\NEW.BIN", 0x40000000u, 0, NULL, 2, 0, NULL);
    check(h != (void *)-1 && sdlf_WriteFile(h, "12345", 5, &got, NULL) && got == 5, "CreateFileA: a new file",
          NULL);
    if (h != (void *)-1)
        sdlf_CloseHandle(h);
    check(file_size("Data/Menus/NEW.BIN") == 5, "the new file: in the folder, with the case asked for", NULL);
    h = sdlf_CreateFileA("DATA\\Menus\\new.bin", 0x80000000u, 1, NULL, 3, 0, NULL);
    check(h != (void *)-1, "the new file: opened again with another case", NULL);
    if (h != (void *)-1)
        sdlf_CloseHandle(h);
    check(sdlf_GetFileAttributesA("data\\MENUS") == 0x10, "GetFileAttributesA of a folder with another case", NULL);
    check(sdlf_CreateDirectoryA("DATA\\Sub", NULL) != 0 && file_size("Data/Sub") >= 0,
          "CreateDirectoryA in a folder with another case", NULL);
    h = sdlf_FindFirstFileA("data\\menus\\*.mnu", wfd);
    check(h != (void *)-1 && strcmp((char *)wfd + 0x2c, "Main.MNU") == 0, "FindFirstFileA in a folder with another "
          "case", h != (void *)-1 ? (char *)wfd + 0x2c : NULL);
    if (h != (void *)-1)
        sdlf_FindClose(h);
    check(sdlf_DeleteFileA("DATA\\MENUS\\new.BIN") != 0 && file_size("Data/Menus/NEW.BIN") < 0,
          "DeleteFileA with another case", NULL);

    /* the ini files */
    n = sdli_GetPrivateProfileStringA("Sect", "key", "dflt", buf, sizeof(buf), ".\\DATA\\cfg.INI");
    check(n == 5 && strcmp(buf, "value") == 0, "GetPrivateProfileStringA of .\\DATA\\cfg.INI", buf);
    check(sdli_WritePrivateProfileStringA("Sect", "new", "x", ".\\data\\CFG.ini") != 0
          && file_size("Data/Cfg.ini") > 20 && file_size("Data/CFG.ini") < 0,
          "WritePrivateProfileStringA: the same file", NULL);

    /* the game's C library */
    check(nfs4_access("DATA\\MENUS\\MAIN.MNU", 0) == 0, "access with another case", NULL);
    check(nfs4_mkdir("data\\NewDir") == 0 && file_size("Data/NewDir") >= 0, "mkdir in a folder with another "
          "case", NULL);
    f = nfs4_fopen("DATA\\MENUS\\main.mnu", "rb");
    memset(buf, 0, sizeof(buf));
    check(f != NULL && fread(buf, 1, 10, f) == 4 && strcmp(buf, "menu") == 0, "fopen with another case",
          NULL);
    if (f != NULL)
        fclose(f);
    p = nfs4_getcwd(buf, sizeof(buf));
    check(p != NULL && strchr(p, '/') == NULL, "getcwd: '\\' between the names", p);

    /* the text mode: "\n" written as "\r\n", read back as "\n" */
    f = nfs4_fopen("data\\text.txt", "wt");
    check(f != NULL && fputs("line 1\nline 2\n", f) >= 0, "fopen wt and fputs", NULL);
    if (f != NULL) {
        check(ftell(f) == 16, "ftell in text mode: the bytes of the file", NULL);
        fclose(f);
    }
    check(file_size("Data/text.txt") == 16, "the file has \\r\\n", NULL);
    f = nfs4_fopen("DATA\\TEXT.TXT", "r");
    memset(buf, 0, sizeof(buf));
    check(f != NULL && fgets(buf, sizeof(buf), f) != NULL && strcmp(buf, "line 1\n") == 0,
          "fopen r and fgets: the line without \\r", NULL);
    if (f != NULL)
        fclose(f);
    f = nfs4_fopen("data\\text.txt", "rb");
    memset(buf, 0, sizeof(buf));
    check(f != NULL && fread(buf, 1, sizeof(buf), f) == 16 && memcmp(buf, "line 1\r\n", 8) == 0,
          "fopen rb: the bytes as they are", NULL);
    if (f != NULL)
        fclose(f);
    check(nfs4_unlink("DATA\\TEXT.txt") == 0 && file_size("Data/text.txt") < 0, "unlink with another case",
          NULL);

    /* chmod as Windows': S_IWRITE (0x80) sets or clears only the write bits (spec R10a review 1: the game's 0x180 on a
       folder, seg066 cardb_delete_dir, kept no x bit) */
    {
        struct stat st;

        check(nfs4_mkdir("data\\ro") == 0, "mkdir data\\ro", NULL);
        check(nfs4_chmod("DATA\\RO", 0x180) == 0 && stat("Data/ro", &st) == 0 && (st.st_mode & S_IXUSR)
              && (st.st_mode & S_IWUSR), "chmod(folder, 0x180): still a folder one can enter", NULL);
        f = nfs4_fopen("data\\ro.txt", "wb");
        if (f != NULL)
            fclose(f);
        check(nfs4_chmod("data\\RO.TXT", 0x100) == 0 && stat("Data/ro.txt", &st) == 0 && !(st.st_mode & 0222)
              && (st.st_mode & S_IRUSR), "chmod(file, 0x100): read-only", NULL);
        check(nfs4_chmod("data\\ro.txt", 0x180) == 0 && stat("Data/ro.txt", &st) == 0 && (st.st_mode & S_IWUSR),
              "chmod(file, 0x180): writable again", NULL);
        nfs4_unlink("data\\ro.txt");
        rmdir("Data/ro");
    }

    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
#else
#include <stdio.h>

int main(void)
{
    printf("sdl_path: the paths of Windows are the system's (test_sdl_file.sh)\n");
    return 0;
}
#endif
