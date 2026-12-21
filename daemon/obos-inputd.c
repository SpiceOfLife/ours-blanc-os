// obos-inputd — the ours-blanc OS "shell daemon" (root).
//   * watches every input device: activity, power key, volume keys, lid, tablet-mode (Type Cover folded back)
//   * screen sleep after idle (backlight off) + lock flag for the on-screen lock screen; power key / lid
//   * Type Cover folded back (SW_TABLET_MODE) -> its keyboard and touchpad are grabbed, so they do nothing
//   * volume keys -> PipeWire default sink (wpctl, as the musician) + on-screen volume indicator
//   * CPU usage and battery, once a second
// State for the launcher/overlay: /run/obos/shell.json   Commands from the launcher: /run/obos/cmd (FIFO, one per line)
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAXDEV 64
#define BITS_PER_LONG (sizeof (long) * 8)
#define NLONGS(x) (((x) + BITS_PER_LONG - 1) / BITS_PER_LONG)
#define TEST_BIT(bit, arr) ((arr[(bit) / BITS_PER_LONG] >> ((bit) % BITS_PER_LONG)) & 1)

static const char* RUN = "/run/obos";
static const char* CONF = "/home/musician/.config/obos/audio.conf";

struct dev { int fd; char path[64]; char name[128]; int cover; int grabbed; int has_tablet_sw; int has_lid; };
static struct dev devs[MAXDEV];
static int ndev;

static double now_s (void) { struct timespec t; clock_gettime (CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static double last_activity;
static int asleep, locked, tablet, lid_closed, rot_lock, brightness_saved = -1, seq, vol = -1, muted, vol_seq;
static int cpu = 0, battery = -1, charging = 0, bright_pct = -1;
static double started_at, lid_changed_at = -1;   // the cover only counts once it has stayed put for 2 s, never in the first minute

static void logf_ (const char* fmt, ...)
{
    va_list ap; va_start (ap, fmt);
    vfprintf (stderr, fmt, ap); fputc ('\n', stderr); va_end (ap);
}

static int read_int (const char* path, int dflt)
{
    FILE* f = fopen (path, "r"); if (! f) return dflt;
    int v = dflt; if (fscanf (f, "%d", &v) != 1) v = dflt; fclose (f); return v;
}
static void write_str (const char* path, const char* s)
{
    int fd = open (path, O_WRONLY); if (fd < 0) return;
    if (write (fd, s, strlen (s)) < 0) {} close (fd);
}

// ------------------------------------------------------------------ backlight
static char bl[256];
static void find_backlight (void)
{
    DIR* d = opendir ("/sys/class/backlight"); if (! d) return;
    struct dirent* e; char best[256] = "";
    while ((e = readdir (d)))
    {
        if (e->d_name[0] == '.') continue;
        snprintf (best, sizeof best, "/sys/class/backlight/%s", e->d_name);
        if (strstr (e->d_name, "intel")) break;   // prefer the GPU's own backlight
    }
    closedir (d);
    snprintf (bl, sizeof bl, "%s", best);
}
static int bl_max (void) { char p[300]; snprintf (p, sizeof p, "%s/max_brightness", bl); return read_int (p, 0); }
static int bl_get (void) { char p[300]; snprintf (p, sizeof p, "%s/brightness", bl); return read_int (p, -1); }
static void bl_set (int v) { char p[300], s[32]; snprintf (p, sizeof p, "%s/brightness", bl); snprintf (s, sizeof s, "%d", v); write_str (p, s); }
static void bl_power (int on) { char p[300]; snprintf (p, sizeof p, "%s/bl_power", bl); write_str (p, on ? "0" : "4"); }
static void update_bright_pct (void)
{
    int m = bl[0] ? bl_max() : 0;
    bright_pct = m > 0 && ! asleep ? (int) (bl_get() * 100.0 / m + 0.5) : bright_pct;
}

// ------------------------------------------------------------------ helpers run as the musician
static int run_as_musician (const char* cmd, char* out, size_t outn)
{
    char full[512];
    snprintf (full, sizeof full, "runuser -u musician -- env XDG_RUNTIME_DIR=/run/user/1000 %s 2>/dev/null", cmd);
    FILE* p = popen (full, "r"); if (! p) return -1;
    size_t n = out ? fread (out, 1, outn - 1, p) : 0;
    if (out) out[n] = 0;
    return pclose (p);
}
static void read_volume (void)
{
    char out[128];
    if (run_as_musician ("wpctl get-volume @DEFAULT_AUDIO_SINK@", out, sizeof out) != 0) return;
    double v; if (sscanf (out, "Volume: %lf", &v) == 1) vol = (int) (v * 100 + 0.5);
    muted = strstr (out, "MUTED") != NULL;
}
static void set_volume (int pct)
{
    if (pct < 0) pct = 0; if (pct > 100) pct = 100;
    char c[128]; snprintf (c, sizeof c, "wpctl set-volume @DEFAULT_AUDIO_SINK@ %d%%", pct);
    run_as_musician (c, NULL, 0);
    if (muted) run_as_musician ("wpctl set-mute @DEFAULT_AUDIO_SINK@ 0", NULL, 0);
    read_volume(); vol_seq++;
}

// ------------------------------------------------------------------ state
static void write_state (void)
{
    char tmp[64], path[64];
    snprintf (tmp, sizeof tmp, "%s/shell.json.tmp", RUN);
    snprintf (path, sizeof path, "%s/shell.json", RUN);
    FILE* f = fopen (tmp, "w"); if (! f) return;
    fprintf (f, "{\"cpu\":%d,\"battery\":%d,\"charging\":%s,\"volume\":%d,\"muted\":%s,\"volSeq\":%d,"
                "\"brightness\":%d,\"asleep\":%s,\"locked\":%s,\"tablet\":%s,\"rotationLock\":%s,\"seq\":%d}\n",
             cpu, battery, charging ? "true" : "false", vol, muted ? "true" : "false", vol_seq,
             bright_pct, asleep ? "true" : "false", locked ? "true" : "false", tablet ? "true" : "false",
             rot_lock ? "true" : "false", ++seq);
    fclose (f);
    chmod (tmp, 0644);
    rename (tmp, path);
    // the rotation script (in the kiosk session) only needs the lock
    char rl[64]; snprintf (rl, sizeof rl, "%s/rotation-lock", RUN);
    if (rot_lock) { FILE* g = fopen (rl, "w"); if (g) fclose (g); } else unlink (rl);
}

static void screen_sleep (int lock)
{
    if (asleep) return;
    if (bl[0]) { brightness_saved = bl_get(); bl_set (0); bl_power (0); }
    asleep = 1; if (lock) locked = 1;
    logf_ ("screen off%s", lock ? " (locked)" : "");
    write_state();
}
static void screen_wake (void)
{
    if (! asleep) return;
    if (bl[0]) { bl_power (1); if (brightness_saved > 0) bl_set (brightness_saved); }
    asleep = 0; last_activity = now_s();
    logf_ ("screen on");
    write_state();
}

// ------------------------------------------------------------------ Type Cover
static void apply_cover_grab (void)
{
    for (int i = 0; i < ndev; ++i)
    {
        if (! devs[i].cover) continue;
        int want = tablet;
        if (want != devs[i].grabbed && ioctl (devs[i].fd, EVIOCGRAB, want ? 1 : 0) == 0)
        {
            devs[i].grabbed = want;
            logf_ ("%s %s", want ? "ignoring (cover folded back):" : "using again:", devs[i].name);
        }
    }
}

// ------------------------------------------------------------------ devices
static int open_dev (const char* path)
{
    for (int i = 0; i < ndev; ++i) if (! strcmp (devs[i].path, path)) return 0;
    if (ndev >= MAXDEV) return -1;
    int fd = open (path, O_RDONLY | O_NONBLOCK | O_CLOEXEC); if (fd < 0) return -1;
    struct dev* d = &devs[ndev];
    memset (d, 0, sizeof *d);
    d->fd = fd; snprintf (d->path, sizeof d->path, "%s", path);
    ioctl (fd, EVIOCGNAME (sizeof d->name), d->name);
    unsigned long sw[NLONGS (SW_CNT)] = { 0 }, swstate[NLONGS (SW_CNT)] = { 0 };
    ioctl (fd, EVIOCGBIT (EV_SW, sizeof sw), sw);
    d->has_tablet_sw = TEST_BIT (SW_TABLET_MODE, sw);
    d->has_lid = TEST_BIT (SW_LID, sw);
    if (d->has_tablet_sw || d->has_lid)
    {
        ioctl (fd, EVIOCGSW (sizeof swstate), swstate);
        if (d->has_tablet_sw) tablet = TEST_BIT (SW_TABLET_MODE, swstate);
        if (d->has_lid) lid_closed = TEST_BIT (SW_LID, swstate);
    }
    // The Type Cover's keyboard and touchpad (not its tablet-mode switch itself)
    d->cover = strcasestr (d->name, "Type Cover") != NULL && ! d->has_tablet_sw;
    ndev++;
    logf_ ("input: %s%s%s%s", d->name, d->cover ? " [cover]" : "", d->has_tablet_sw ? " [tablet-mode switch]" : "",
           d->has_lid ? " [lid]" : "");
    apply_cover_grab();
    return 0;
}
static void scan_devs (void)
{
    DIR* dd = opendir ("/dev/input"); if (! dd) return;
    struct dirent* e;
    while ((e = readdir (dd)))
        if (! strncmp (e->d_name, "event", 5))
        {
            char p[64]; snprintf (p, sizeof p, "/dev/input/%s", e->d_name);
            open_dev (p);
        }
    closedir (dd);
}
static void drop_dev (int i)
{
    close (devs[i].fd);
    devs[i] = devs[--ndev];
}

// ------------------------------------------------------------------ CPU / battery / audio activity
static unsigned long long prev_total, prev_idle;
static void sample_cpu (void)
{
    FILE* f = fopen ("/proc/stat", "r"); if (! f) return;
    unsigned long long u, n, s, i, w, irq, sirq, st;
    if (fscanf (f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &u, &n, &s, &i, &w, &irq, &sirq, &st) == 8)
    {
        unsigned long long idle = i + w, total = u + n + s + i + w + irq + sirq + st;
        if (prev_total && total > prev_total) cpu = (int) (100.0 * (1.0 - (double) (idle - prev_idle) / (total - prev_total)) + 0.5);
        prev_total = total; prev_idle = idle;
    }
    fclose (f);
}
static void sample_battery (void)
{
    DIR* d = opendir ("/sys/class/power_supply"); if (! d) return;
    struct dirent* e; int found = 0;
    while ((e = readdir (d)))
    {
        char p[300], t[32] = "";
        snprintf (p, sizeof p, "/sys/class/power_supply/%s/type", e->d_name);
        FILE* f = fopen (p, "r"); if (! f) continue;
        if (fscanf (f, "%31s", t) != 1) t[0] = 0; fclose (f);
        if (strcmp (t, "Battery")) continue;
        snprintf (p, sizeof p, "/sys/class/power_supply/%s/capacity", e->d_name);
        battery = read_int (p, -1);
        snprintf (p, sizeof p, "/sys/class/power_supply/%s/status", e->d_name);
        f = fopen (p, "r"); char st[32] = "";
        if (f) { if (fscanf (f, "%31s", st) != 1) st[0] = 0; fclose (f); }
        charging = ! strcmp (st, "Charging") || ! strcmp (st, "Full") || ! strcmp (st, "Not");
        found = 1; break;
    }
    closedir (d);
    if (! found) battery = -1;
}
static int audio_running (void)   // any ALSA playback/capture stream running = someone is making music
{
    FILE* p = popen ("grep -ls RUNNING /proc/asound/card*/pcm*/sub*/status 2>/dev/null", "r");
    if (! p) return 0;
    char buf[256]; int any = fgets (buf, sizeof buf, p) != NULL; pclose (p);
    return any;
}
static int sleep_minutes (void)
{
    FILE* f = fopen (CONF, "r"); if (! f) return 10;
    char line[128]; int m = 10;
    while (fgets (line, sizeof line, f)) if (! strncmp (line, "SLEEP=", 6)) m = atoi (line + 6);
    fclose (f);
    return m;
}
static int conf_rotlock (void)
{
    FILE* f = fopen (CONF, "r"); if (! f) return 0;
    char line[128]; int v = 0;
    while (fgets (line, sizeof line, f)) if (! strncmp (line, "ROTLOCK=", 8)) v = atoi (line + 8);
    fclose (f);
    return v;
}

// ------------------------------------------------------------------ commands
static void reboot_to_windows (void)
{
    // grub.cfg boots "Windows" once when obos_win=1 is in the boot partition's grubenv.
    int rc = system ("set -e; M=/run/live/medium; mount -o remount,rw $M; "
                     "grub-editenv $M/boot/grub/grubenv set obos_win=1; sync; mount -o remount,ro $M || true");
    logf_ ("restart to Windows (grubenv %s)", rc == 0 ? "set" : "FAILED");
    if (rc == 0) { if (system ("systemctl reboot") != 0) {} }
}
static void handle_cmd (char* line)
{
    line[strcspn (line, "\r\n")] = 0;
    int v;
    if (! strcmp (line, "sleep")) screen_sleep (1);
    else if (! strcmp (line, "wake")) screen_wake();
    else if (! strcmp (line, "lock")) { locked = 1; write_state(); }
    else if (! strcmp (line, "unlock")) { locked = 0; screen_wake(); write_state(); }
    else if (! strcmp (line, "vol+")) { read_volume(); set_volume ((vol < 0 ? 50 : vol) + 5); write_state(); }
    else if (! strcmp (line, "vol-")) { read_volume(); set_volume ((vol < 0 ? 50 : vol) - 5); write_state(); }
    else if (! strcmp (line, "mute")) { run_as_musician ("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle", NULL, 0); read_volume(); vol_seq++; write_state(); }
    else if (sscanf (line, "vol %d", &v) == 1) { set_volume (v); write_state(); }
    else if (sscanf (line, "bright %d", &v) == 1 && bl[0])
    {
        if (v < 3) v = 3; if (v > 100) v = 100;
        bl_set ((int) (bl_max() * v / 100.0 + 0.5)); update_bright_pct(); write_state();
    }
    else if (sscanf (line, "rotlock %d", &v) == 1) { rot_lock = v != 0; write_state(); }
    else if (! strcmp (line, "windows")) reboot_to_windows();
    else if (! strcmp (line, "activity")) { last_activity = now_s(); }
    else if (line[0]) logf_ ("unknown command: %s", line);
}

int main (void)
{
    signal (SIGPIPE, SIG_IGN);
    signal (SIGCHLD, SIG_DFL);
    mkdir (RUN, 0755);
    char fifo[64]; snprintf (fifo, sizeof fifo, "%s/cmd", RUN);
    unlink (fifo);
    if (mkfifo (fifo, 0622) != 0) logf_ ("mkfifo: %s", strerror (errno));
    chmod (fifo, 0622);
    int cmdfd = open (fifo, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    find_backlight();
    update_bright_pct();
    rot_lock = conf_rotlock();
    last_activity = started_at = now_s();
    scan_devs();
    read_volume();
    write_state();
    logf_ ("obos-inputd: backlight %s, %d input devices", bl[0] ? bl : "none", ndev);

    double next_tick = 0, next_scan = 0, next_vol = 0;
    char cmdbuf[1024]; size_t cmdlen = 0;
    for (;;)
    {
        struct pollfd p[MAXDEV + 1];
        for (int i = 0; i < ndev; ++i) { p[i].fd = devs[i].fd; p[i].events = POLLIN; p[i].revents = 0; }
        p[ndev].fd = cmdfd; p[ndev].events = POLLIN; p[ndev].revents = 0;
        int n = poll (p, (nfds_t) ndev + 1, 500);
        double t = now_s();
        if (n > 0)
        {
            for (int i = ndev - 1; i >= 0; --i)
            {
                if (p[i].revents & (POLLERR | POLLHUP | POLLNVAL)) { logf_ ("input gone: %s", devs[i].name); drop_dev (i); continue; }
                if (! (p[i].revents & POLLIN)) continue;
                struct input_event ev[64];
                ssize_t r;
                while ((r = read (devs[i].fd, ev, sizeof ev)) > 0)
                {
                    for (size_t k = 0; k < (size_t) r / sizeof ev[0]; ++k)
                    {
                        struct input_event* e = &ev[k];
                        if (e->type == EV_SW && e->code == SW_TABLET_MODE)
                        {
                            tablet = e->value != 0; apply_cover_grab(); write_state();
                            continue;
                        }
                        if (e->type == EV_SW && e->code == SW_LID)
                        {
                            lid_closed = e->value != 0;
                            lid_changed_at = t;
                            if (! lid_closed) screen_wake();
                            continue;
                        }
                        if (devs[i].grabbed) continue;   // the folded-back cover does nothing
                        if (e->type == EV_KEY && e->value == 1)
                        {
                            if (e->code == KEY_POWER) { if (asleep) screen_wake(); else screen_sleep (1); continue; }
                            if (e->code == KEY_VOLUMEUP) { read_volume(); set_volume ((vol < 0 ? 50 : vol) + 5); write_state(); }
                            else if (e->code == KEY_VOLUMEDOWN) { read_volume(); set_volume ((vol < 0 ? 50 : vol) - 5); write_state(); }
                            else if (e->code == KEY_MUTE) handle_cmd ((char[]) { "mute" });
                        }
                        if (e->type == EV_KEY || e->type == EV_ABS || e->type == EV_REL)
                        {
                            last_activity = t;
                            if (asleep && ! (e->type == EV_KEY && e->code == KEY_POWER)) screen_wake();
                        }
                    }
                }
                if (r < 0 && errno != EAGAIN) { logf_ ("input error: %s", devs[i].name); drop_dev (i); }
            }
            if (p[ndev].revents & POLLIN)
            {
                ssize_t r = read (cmdfd, cmdbuf + cmdlen, sizeof cmdbuf - 1 - cmdlen);
                if (r > 0)
                {
                    cmdlen += (size_t) r; cmdbuf[cmdlen] = 0;
                    char* nl;
                    while ((nl = strchr (cmdbuf, '\n')))
                    {
                        *nl = 0; handle_cmd (cmdbuf);
                        memmove (cmdbuf, nl + 1, cmdlen - (size_t) (nl + 1 - cmdbuf) + 1);
                        cmdlen -= (size_t) (nl + 1 - cmdbuf);
                    }
                    if (cmdlen >= sizeof cmdbuf - 1) cmdlen = 0;
                }
            }
        }
        if (t >= next_scan) { scan_devs(); next_scan = t + 2; }
        if (t >= next_vol) { read_volume(); next_vol = t + 10; }
        if (t >= next_tick)
        {
            next_tick = t + 1;
            sample_cpu(); sample_battery(); update_bright_pct();
            if (lid_closed && lid_changed_at >= 0 && t - lid_changed_at > 2.0 && t - started_at > 60.0) { lid_changed_at = -1; screen_sleep (1); }
            const int mins = sleep_minutes();
            if (! asleep && mins > 0 && t - last_activity > mins * 60.0)
            {
                if (audio_running()) last_activity = t;   // never during a performance / playback
                else screen_sleep (1);
            }
            write_state();
        }
    }
}
