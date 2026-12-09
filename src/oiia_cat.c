/*
 * oiia_cat.c - OIIA OIIA Spinning-Cat Easter Egg (ASCII, Terminal, mit Ton)
 *
 * Siehe oiia_cat.h fuer die Verwendung.
 *
 * Eigenstaendig testen:
 *   Linux/macOS: gcc -std=c99 -O2 -DOIIA_CAT_DEMO oiia_cat.c oiia_cat_sound.c -o oiia
 *   Windows    : gcc -std=c99 -O2 -DOIIA_CAT_DEMO oiia_cat.c oiia_cat_sound.c -o oiia.exe -lwinmm
 */

/* Muss vor allen #include stehen (nanosleep, mkstemps, kill, ...) */
#if !defined(_WIN32) && !defined(_DEFAULT_SOURCE)
  #define _DEFAULT_SOURCE
#endif

#include "../include/oiia_cat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
  #include <mmsystem.h>
  #include <conio.h>
  #ifdef _MSC_VER
    #pragma comment(lib, "winmm.lib")
  #endif
#else
  #include <time.h>
  #include <unistd.h>
  #include <fcntl.h>
  #include <termios.h>
  #include <sys/ioctl.h>
  #include <sys/types.h>
  #include <sys/wait.h>
#endif

/*
 * Ausgleich fuer die Startverzoegerung des Audio-Players (ms).
 * Unter Linux/macOS startet ein externer Player, der etwas braucht.
 */
#ifndef OIIA_CAT_SYNC_MS
  #ifdef _WIN32
    #define OIIA_CAT_SYNC_MS 0
  #else
    #define OIIA_CAT_SYNC_MS 120
  #endif
#endif

/* ------------------------------------------------------------------ */
/* Ton-Daten (aus oiia_cat_sound.c)                                    */
/* ------------------------------------------------------------------ */
#ifndef OIIA_CAT_NO_SOUND
extern const unsigned char oiia_cat_wav[];
extern const unsigned long oiia_cat_wav_size;
extern const unsigned long oiia_cat_sound_ms;
extern const unsigned long oiia_cat_segments[][2];
extern const int           oiia_cat_segment_count;
#endif

/* ------------------------------------------------------------------ */
/* Bilder: stehende Katze, Drehung um die senkrechte Achse             */
/* ------------------------------------------------------------------ */

#define CAT_W 44          /* Breite jedes Bildes */
#define CAT_H 15          /* Hoehe jedes Bildes  */

/* Startbild: steht still, Blick nach vorne, Maul zu */
static const char *const CAT_IDLE[CAT_H] = {
    "              /\\             /\\",
    "             /  \\___________/  \\",
    "            /    \\\\  |||  //    \\",
    "           |                     |",
    "           |    .--.     .--.    |",
    "          |    ( @@ )   ( @@ )    |",
    "          |     '--'     '--'     |",
    "      ----=-         \\_/         -=----",
    "      ----=-       \\__|__/       -=----",
    "           \\                     /",
    "             '-._____________.-'",
    "               /  \\\\  |  //  \\",
    "              /               \\",
    "             |   |         |   |",
    "            (__(__)       (__)__)",
};

/* Drehung: vorne (Maul offen - OIIA!) */
static const char *const SPIN_FRONT[CAT_H] = {
    "              /\\             /\\",
    "             /  \\___________/  \\",
    "            /    \\\\  |||  //    \\",
    "           |                     |",
    "           |    .--.     .--.    |",
    "          |    ( @@ )   ( @@ )    |",
    "          |     '--'     '--'     |",
    "      ----=-         \\_/         -=----",
    "      ----=-       \\_(O)_/       -=----",
    "           \\                     /",
    "             '-._____________.-'",
    "               /  \\\\  |  //  \\",
    "              /               \\",
    "              \\_______________/",
    "",
};

/* Drehung: 3/4 von vorne */
static const char *const SPIN_34[CAT_H] = {
    "                   /\\          /\\",
    "                  /  \\________/  \\",
    "                 /   \\\\  |||  //  \\",
    "                |                   |",
    "                |   .-.     .--.     |",
    "               |   ( @ )   ( @@ )    |",
    "               |    '-'     '--'     |",
    "  _            -=-        \\_/      -=---",
    " ( \\           -=-      \\_(O)_/    -=---",
    "  \\ \\___________\\                   /",
    "   \\              '-.____________.-'",
    "    |  \\\\\\    \\\\\\   /  \\\\ | //  \\",
    "    |              /             \\",
    "     \\_____________\\_____________/",
    "",
};

/* Drehung: Profil */
static const char *const SPIN_SIDE[CAT_H] = {
    "                           /\\   /\\",
    "                          /  \\_/  \\",
    "                         /  \\\\ //  \\",
    "                         |          |",
    "                         |     .-.   \\",
    "                         |    ( @ )   \\",
    "                         |     '-'  _  >",
    "   _                      \\        (O)=-",
    "  ( \\                      \\_      ==-",
    "   \\ \\_______________________'-.__.-'",
    "    \\                         \\",
    "     |  \\\\\\    \\\\\\    \\\\\\     |",
    "     |                         |",
    "      \\_______________________/",
    "",
};

/* Drehung: 3/4 von hinten */
static const char *const SPIN_34BACK[CAT_H] = {
    "                   /\\          /\\",
    "                  /  \\________/  \\",
    "                 /     \\\\ | //    \\",
    "                |                   |",
    "                |      \\\\ | //      |",
    "               |                     \\",
    "               |       \\\\ | //       |",
    "  _             \\                   =--",
    " ( \\             \\                  /",
    "  \\ \\_____________\\                /",
    "   \\               '-.__________.-'",
    "    |  \\\\\\    \\\\\\   /    | |     \\",
    "    |              /     | |     \\",
    "     \\_____________\\_____|_|_____/",
    "",
};

/* Drehung: hinten */
static const char *const SPIN_BACK[CAT_H] = {
    "              /\\             /\\",
    "             /  \\___________/  \\",
    "            /      \\\\ | //      \\",
    "           |                     |",
    "           |       \\\\ | //       |",
    "          |                       |",
    "          |        \\\\ | //        |",
    "      ----=                       =----",
    "          \\                       /",
    "           \\                     /",
    "             '-._____________.-'",
    "               /  \\\\  |  //  \\",
    "              /    \\\\ | //    \\",
    "              \\_______J_______/",
    "",
};

/* Reihenfolge einer vollen Umdrehung: Bild + Spiegel-Flag.
 * Die zweite Haelfte der Drehung wird zur Laufzeit gespiegelt. */
struct spin_step { const char *const *img; int mirror; };

static const struct spin_step SPIN_SEQ[] = {
    { SPIN_FRONT,  0 },
    { SPIN_34,     0 },
    { SPIN_SIDE,   0 },
    { SPIN_34BACK, 0 },
    { SPIN_BACK,   0 },
    { SPIN_34BACK, 1 },
    { SPIN_SIDE,   1 },
    { SPIN_34,     1 },
};
#define SPIN_LEN ((int)(sizeof SPIN_SEQ / sizeof SPIN_SEQ[0]))

/* Untertitel, der waehrend der Drehung mitlaeuft */
static const char *const CAPTIONS[] = {
    "O", "O I", "O I I", "O I I A",
    "O I I A  O", "O I I A  O I", "O I I A  O I I", "O I I A  O I I A",
};
#define CAPTION_LEN ((int)(sizeof CAPTIONS / sizeof CAPTIONS[0]))

/* ------------------------------------------------------------------ */
/* Zeit, Schlafen, Terminalgroesse                                     */
/* ------------------------------------------------------------------ */

static unsigned long now_ms(void)
{
#ifdef _WIN32
    return (unsigned long)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long)ts.tv_sec * 1000UL + (unsigned long)(ts.tv_nsec / 1000000L);
#endif
}

static void sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec ts;
    ts.tv_sec  = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
#endif
}

static void term_size(int *cols, int *rows)
{
    *cols = 80; *rows = 24;
#ifdef _WIN32
    {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
            *cols = csbi.srWindow.Right  - csbi.srWindow.Left + 1;
            *rows = csbi.srWindow.Bottom - csbi.srWindow.Top  + 1;
        }
    }
#else
    {
        struct winsize ws;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row) {
            *cols = ws.ws_col;
            *rows = ws.ws_row;
        }
    }
#endif
}

/* ------------------------------------------------------------------ */
/* Ton                                                                 */
/* ------------------------------------------------------------------ */

#ifdef OIIA_CAT_NO_SOUND
static void sound_start(void) { }
static void sound_stop(void)  { }
static void sound_cleanup(void) { sound_stop(); }
#elif defined(_WIN32)
static void sound_start(void)
{
    PlaySoundA((LPCSTR)oiia_cat_wav, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}
static void sound_stop(void)    { PlaySoundA(NULL, NULL, 0); }
static void sound_cleanup(void) { sound_stop(); }
#else
static pid_t g_sound_pid = -1;
static char  g_wav_path[64] = "";

/* WAV einmal in eine temporaere Datei schreiben (fuer den Player) */
static int sound_prepare(void)
{
    int fd;
    if (g_wav_path[0]) return 1;
    strcpy(g_wav_path, "/tmp/oiia_cat_XXXXXX.wav");
    fd = mkstemps(g_wav_path, 4);
    if (fd < 0) { g_wav_path[0] = '\0'; return 0; }
    if (write(fd, oiia_cat_wav, oiia_cat_wav_size) != (ssize_t)oiia_cat_wav_size) {
        close(fd); unlink(g_wav_path); g_wav_path[0] = '\0'; return 0;
    }
    close(fd);
    return 1;
}

static void sound_stop(void)
{
    if (g_sound_pid > 0) {
        kill(g_sound_pid, SIGTERM);
        waitpid(g_sound_pid, NULL, 0);
    }
    g_sound_pid = -1;
}

/* Spielt die Datei mit dem ersten vorhandenen Player ab (Hintergrund) */
static void sound_start(void)
{
    pid_t pid;
    sound_stop();
    if (!sound_prepare()) return;

    pid = fork();
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
        }
        execlp("afplay",  "afplay",  g_wav_path, (char *)NULL);          /* macOS    */
        execlp("paplay",  "paplay",  g_wav_path, (char *)NULL);          /* Pulse    */
        execlp("pw-play", "pw-play", g_wav_path, (char *)NULL);          /* PipeWire */
        execlp("aplay",   "aplay", "-q", g_wav_path, (char *)NULL);      /* ALSA     */
        execlp("ffplay",  "ffplay", "-nodisp", "-autoexit", "-loglevel", "quiet",
               g_wav_path, (char *)NULL);
        _exit(127);
    }
    g_sound_pid = pid;
}

static void sound_cleanup(void)
{
    sound_stop();
    if (g_wav_path[0]) { unlink(g_wav_path); g_wav_path[0] = '\0'; }
}
#endif

/* Laeuft zum Zeitpunkt t (ms ab Songbeginn) gerade Musik? */
static int music_playing(unsigned long t)
{
#ifdef OIIA_CAT_NO_SOUND
    (void)t;
    return 1;
#else
    int i;
    for (i = 0; i < oiia_cat_segment_count; i++)
        if (t >= oiia_cat_segments[i][0] && t < oiia_cat_segments[i][1])
            return 1;
    return 0;
#endif
}

/* ------------------------------------------------------------------ */
/* Tastatur: Enter ohne Blockieren erkennen                            */
/* ------------------------------------------------------------------ */

#ifdef _WIN32
static DWORD g_old_mode;
static int   g_mode_saved = 0;

static void term_raw_on(void)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(h, &mode)) {
        g_old_mode = mode;
        g_mode_saved = 1;
        SetConsoleMode(h, mode | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */);
    }
}
static void term_raw_off(void)
{
    if (g_mode_saved)
        SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), g_old_mode);
    g_mode_saved = 0;
}
static int enter_pressed(void)
{
    while (_kbhit()) {
        int c = _getch();
        if (c == '\r' || c == '\n') return 1;
    }
    return 0;
}
#else
static struct termios g_old_tio;
static int g_tio_saved = 0;

static void term_raw_on(void)
{
    struct termios t;
    if (!isatty(STDIN_FILENO) || tcgetattr(STDIN_FILENO, &g_old_tio) != 0)
        return;
    t = g_old_tio;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    t.c_cc[VMIN]  = 0;
    t.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    g_tio_saved = 1;
}
static void term_raw_off(void)
{
    if (g_tio_saved)
        tcsetattr(STDIN_FILENO, TCSANOW, &g_old_tio);
    g_tio_saved = 0;
}
static int enter_pressed(void)
{
    char c;
    if (!g_tio_saved) return 0;
    while (read(STDIN_FILENO, &c, 1) == 1)
        if (c == '\n' || c == '\r') return 1;
    return 0;
}
#endif

/* ------------------------------------------------------------------ */
/* Terminal betreten / verlassen                                       */
/* ------------------------------------------------------------------ */

/* Alternativer Bildschirm an, Cursor aus, Bild loeschen */
static const char TERM_ENTER[] = "\033[?1049h\033[?25l\033[2J";
/* Farbe zuruecksetzen, Cursor an, zurueck zum normalen Bildschirm */
static const char TERM_LEAVE[] = "\033[0m\033[?25h\033[?1049l";

static void (*g_old_sigint)(int) = SIG_DFL;

/* Bei Ctrl+C alles sauber zuruecksetzen, dann normal beenden */
static void on_sigint(int sig)
{
    sound_cleanup();
#ifdef _WIN32
    fputs(TERM_LEAVE, stdout);
    fflush(stdout);
#else
    if (write(STDOUT_FILENO, TERM_LEAVE, sizeof TERM_LEAVE - 1) < 0) { /* egal */ }
#endif
    term_raw_off();
    signal(sig, g_old_sigint);
    raise(sig);
}

/* ------------------------------------------------------------------ */
/* Zeichnen                                                            */
/* ------------------------------------------------------------------ */

static char mirror_char(char c)
{
    switch (c) {
        case '/':  return '\\';
        case '\\': return '/';
        case '(':  return ')';
        case ')':  return '(';
        case '<':  return '>';
        case '>':  return '<';
        case '[':  return ']';
        case ']':  return '[';
        default:   return c;
    }
}

/* Zeile auf CAT_W auffuellen und optional horizontal spiegeln */
static void prepare_line(const char *src, int mirror, char out[CAT_W + 1])
{
    int len = (int)strlen(src), i;
    if (len > CAT_W) len = CAT_W;

    for (i = 0; i < CAT_W; i++)
        out[i] = (i < len) ? src[i] : ' ';
    out[CAT_W] = '\0';

    if (mirror) {
        for (i = 0; i < CAT_W / 2; i++) {
            char a = out[i], b = out[CAT_W - 1 - i];
            out[i] = mirror_char(b);
            out[CAT_W - 1 - i] = mirror_char(a);
        }
        if (CAT_W % 2)
            out[CAT_W / 2] = mirror_char(out[CAT_W / 2]);
    }
}

/* Text zentriert in ein Feld der Breite CAT_W setzen */
static void center_text(const char *src, char out[CAT_W + 1])
{
    int len = (int)strlen(src), pad, i;
    if (len > CAT_W) len = CAT_W;
    pad = (CAT_W - len) / 2;
    for (i = 0; i < CAT_W; i++)
        out[i] = (i >= pad && i < pad + len) ? src[i - pad] : ' ';
    out[CAT_W] = '\0';
}

/*
 * Ein komplettes Bild in einen Puffer schreiben und mit einem einzigen
 * fwrite ausgeben. Kein Bildschirm-Loeschen pro Bild -> kein Flackern.
 */
static void draw(const char *const *img, int mirror, const char *caption)
{
    static int last_cols = -1, last_rows = -1;
    char buf[4096];
    char line[CAT_W + 1];
    int cols, rows, top, left, y, n = 0;

    term_size(&cols, &rows);
    if (cols != last_cols || rows != last_rows) {   /* Fenstergroesse geaendert */
        n += sprintf(buf + n, "\033[2J");
        last_cols = cols; last_rows = rows;
    }
    top  = (rows - (CAT_H + 4)) / 2 + 1;
    left = (cols - CAT_W) / 2 + 1;
    if (top  < 1) top  = 1;
    if (left < 1) left = 1;

    n += sprintf(buf + n, "\033[1;97m");                     /* hell-weiss */
    for (y = 0; y < CAT_H; y++) {
        prepare_line(img[y], mirror, line);
        n += sprintf(buf + n, "\033[%d;%dH%s", top + y, left, line);
    }

    center_text(caption ? caption : "", line);
    n += sprintf(buf + n, "\033[0;1;93m\033[%d;%dH%s",       /* gelb */
                 top + CAT_H + 1, left, line);

    center_text("[Enter] = Stopp", line);
    n += sprintf(buf + n, "\033[0;90m\033[%d;%dH%s\033[0m",  /* grau */
                 top + CAT_H + 3, left, line);

    fwrite(buf, 1, (size_t)n, stdout);
    fflush(stdout);
}

/* ------------------------------------------------------------------ */
/* Oeffentliche Funktionen                                             */
/* ------------------------------------------------------------------ */

void oiia_cat_run_ex(int frame_ms)
{
#ifdef OIIA_CAT_NO_SOUND
    const unsigned long song_ms = 0;
#else
    const unsigned long song_ms = oiia_cat_sound_ms;
#endif
    unsigned long t0, spin_t0 = 0;
    int spinning = 0, last_state = -2;

    if (frame_ms < 10) frame_ms = 10;

    fflush(stdout);
    term_raw_on();
    g_old_sigint = signal(SIGINT, on_sigint);
    fputs(TERM_ENTER, stdout);

    sound_start();
    t0 = now_ms();

    for (;;) {
        unsigned long now = now_ms();
        unsigned long t   = now - t0;
        long ts;
        int state;

        /* Song zu Ende -> von vorne (Ton und Animation neu synchron) */
        if (song_ms && t >= song_ms) {
            sound_start();
            t0 = now = now_ms();
            t  = 0;
        }

        /* Zeit im Song, um die Startverzoegerung des Players korrigiert */
        ts = (long)t - (long)OIIA_CAT_SYNC_MS;
        if (ts >= 0 && music_playing((unsigned long)ts)) {
            if (!spinning) { spinning = 1; spin_t0 = t; }   /* startet vorne */
            state = (int)((t - spin_t0) / (unsigned long)frame_ms);
        } else {
            spinning = 0;
            state = -1;                                      /* Startbild */
        }

        if (state != last_state) {
            if (state < 0) {
                draw(CAT_IDLE, 0, "");
            } else {
                const struct spin_step *s = &SPIN_SEQ[state % SPIN_LEN];
                /* Untertitel wechselt alle 4 Bilder (= halbe Umdrehung) */
                draw(s->img, s->mirror, CAPTIONS[(state / 4) % CAPTION_LEN]);
            }
            last_state = state;
        }

        if (enter_pressed())
            break;
        sleep_ms(5);
    }

    sound_cleanup();
    fputs(TERM_LEAVE, stdout);
    fflush(stdout);
    signal(SIGINT, g_old_sigint);
    term_raw_off();
}

void oiia_cat_run(void)
{
    oiia_cat_run_ex(45);
}

/* ------------------------------------------------------------------ */
/* Optionales Demo-Programm                                            */
/* ------------------------------------------------------------------ */
#ifdef OIIA_CAT_DEMO
static void wait_enter(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

// int main(void)
// {
//     printf("Hauptprogramm laeuft...\n");
//     printf("Enter druecken, um das Easter Egg zu starten.");
//     fflush(stdout);
//     wait_enter();

//     oiia_cat_run();

//     printf("...und zurueck im Hauptprogramm.\n");
//     printf("Enter druecken zum Beenden.");
//     fflush(stdout);
//     wait_enter();
//     return 0;
// }
#endif
