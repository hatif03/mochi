// Linux host: microphone (PulseAudio, or PipeWire's pulse server, through libpulse-simple loaded at
// run time), talk keys (evdev), paste (a uinput keyboard, else xdotool or wtype), clipboard
// (wl-clipboard on Wayland, xclip or xsel on X11), start at login (XDG autostart), cues, and the AI
// formatting key in a file only this user can read.
//
// Reading /dev/input and writing /dev/uinput need the `input` group and a udev rule for uinput
// (docs/INSTALL.md). There is no tray icon: a right-click on the bar opens the window instead.
#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <math.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

static char tb_err[256];
static void tb_set_err(const char *s) { snprintf(tb_err, sizeof tb_err, "%s", s); }

uint64_t tb_last_error(uint8_t *buf, size_t len) {
    size_t n = strlen(tb_err);
    if (n > len) n = len;
    memcpy(buf, tb_err, n);
    return n;
}

static uint64_t now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static void sleep_ms(int ms) {
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

// ---- child processes ------------------------------------------------------------------------

static void *reap_main(void *arg) {
    pid_t pid = (pid_t)(intptr_t)arg;
    while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {}
    return NULL;
}

// Starts argv and lets it run; a thread reaps it. Returns 0 if it started.
static int spawn_detached(const char *const argv[]) {
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&fa, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", O_WRONLY, 0);
    pid_t pid;
    int r = posix_spawnp(&pid, argv[0], &fa, NULL, (char *const *)argv, environ);
    posix_spawn_file_actions_destroy(&fa);
    if (r != 0) return -1;
    pthread_t t;
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&t, &a, reap_main, (void *)(intptr_t)pid) != 0) waitpid(pid, NULL, WNOHANG);
    pthread_attr_destroy(&a);
    return 0;
}

// Runs argv with `in` on its stdin and waits up to `timeout_ms`. With `out`, up to `cap` bytes of
// its stdout land there. Returns the bytes read (0 without `out`), or -1 if it did not run, failed
// or ran out of time. Without `out`, stdout is /dev/null: wl-copy and xclip leave a child behind
// that serves the clipboard, and it must not hold our pipe open.
static long run_io(const char *const argv[], const uint8_t *in, size_t in_n, uint8_t *out, size_t cap, int timeout_ms) {
    int pin[2], pout[2] = { -1, -1 };
    if (pipe2(pin, O_CLOEXEC) < 0) return -1;
    if (out && pipe2(pout, O_CLOEXEC) < 0) { close(pin[0]); close(pin[1]); return -1; }
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, pin[0], 0);
    if (out) posix_spawn_file_actions_adddup2(&fa, pout[1], 1);
    else posix_spawn_file_actions_addopen(&fa, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", O_WRONLY, 0);
    pid_t pid;
    int r = posix_spawnp(&pid, argv[0], &fa, NULL, (char *const *)argv, environ);
    posix_spawn_file_actions_destroy(&fa);
    close(pin[0]);
    if (out) close(pout[1]);
    if (r != 0) { close(pin[1]); if (out) close(pout[0]); return -1; }
    uint64_t deadline = now_ms() + (uint64_t)timeout_ms;
    int fail = 0;
    size_t off = 0, got = 0;
    int in_fd = pin[1], out_fd = out ? pout[0] : -1;
    fcntl(in_fd, F_SETFL, O_NONBLOCK);
    if (in_n == 0) { close(in_fd); in_fd = -1; }
    while ((in_fd >= 0 || out_fd >= 0) && !fail) {
        uint64_t now = now_ms();
        if (now >= deadline) { fail = 1; break; }
        struct pollfd p[2];
        int np = 0, wi = -1, ri = -1;
        if (in_fd >= 0) { p[np].fd = in_fd; p[np].events = POLLOUT; p[np].revents = 0; wi = np++; }
        if (out_fd >= 0) { p[np].fd = out_fd; p[np].events = POLLIN; p[np].revents = 0; ri = np++; }
        if (poll(p, (nfds_t)np, (int)(deadline - now)) < 0) { if (errno == EINTR) continue; fail = 1; break; }
        if (wi >= 0 && p[wi].revents) {
            ssize_t w = (p[wi].revents & POLLOUT) ? write(in_fd, in + off, in_n - off) : -1;
            if (w > 0) off += (size_t)w;
            if (w < 0 && errno != EAGAIN && errno != EINTR) fail = 1;
            if (off == in_n || fail) { close(in_fd); in_fd = -1; }
        }
        if (ri >= 0 && p[ri].revents) {
            uint8_t spill[4096];
            uint8_t *dst = got < cap ? out + got : spill;
            size_t room = got < cap ? cap - got : sizeof spill;
            ssize_t n = read(out_fd, dst, room);
            if (n > 0 && got < cap) got += (size_t)n;
            if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) { close(out_fd); out_fd = -1; }
        }
    }
    if (in_fd >= 0) close(in_fd);
    if (out_fd >= 0) close(out_fd);
    int status = 0;
    for (;;) {
        pid_t w = waitpid(pid, &status, WNOHANG);
        if (w == pid) break;
        if (w < 0 && errno != EINTR) { fail = 1; break; }
        if (now_ms() >= deadline) { kill(pid, SIGKILL); waitpid(pid, &status, 0); fail = 1; break; }
        sleep_ms(2);
    }
    if (fail || !WIFEXITED(status) || WEXITSTATUS(status) != 0) return -1;
    return (long)got;
}

// ---- PulseAudio simple API, loaded when first needed -----------------------------------------
// The sound server resamples to what Mochi asks for: 16 kHz mono float32.

typedef struct { int format; uint32_t rate; uint8_t channels; } tb_pa_spec;
typedef struct { uint32_t maxlength, tlength, prebuf, minreq, fragsize; } tb_pa_attr;
enum { TB_PA_S16LE = 3, TB_PA_FLOAT32LE = 5, TB_PA_PLAYBACK = 1, TB_PA_RECORD = 2, TB_PA_ERR_ACCESS = 1 };

static struct {
    int tried, ok;
    void *(*open)(const char *, const char *, int, const char *, const char *, const tb_pa_spec *, const void *, const tb_pa_attr *, int *);
    int (*read)(void *, void *, size_t, int *);
    int (*write)(void *, const void *, size_t, int *);
    int (*drain)(void *, int *);
    void (*close)(void *);
} pa;
static pthread_mutex_t pa_lock = PTHREAD_MUTEX_INITIALIZER;

static int pa_load(void) {
    pthread_mutex_lock(&pa_lock);
    if (!pa.tried) {
        pa.tried = 1;
        void *h = dlopen("libpulse-simple.so.0", RTLD_NOW | RTLD_LOCAL);
        if (h) {
            *(void **)&pa.open = dlsym(h, "pa_simple_new");
            *(void **)&pa.read = dlsym(h, "pa_simple_read");
            *(void **)&pa.write = dlsym(h, "pa_simple_write");
            *(void **)&pa.drain = dlsym(h, "pa_simple_drain");
            *(void **)&pa.close = dlsym(h, "pa_simple_free");
            pa.ok = pa.open && pa.read && pa.write && pa.drain && pa.close;
        }
    }
    int ok = pa.ok;
    pthread_mutex_unlock(&pa_lock);
    return ok;
}

// ---- microphone ------------------------------------------------------------------------------

static pthread_mutex_t mic_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t mic_thread;
static int mic_thread_live;
static atomic_int mic_stop_req;
static atomic_int mic_stopped = 1;
static atomic_int mic_ready;
static atomic_int mic_was_denied;
static float *mic_buf;
static size_t mic_len, mic_cap;
static char mic_desc[192];

int32_t tb_mic_denied(void) { return atomic_load(&mic_was_denied) ? 1 : 0; }

static void *mic_main(void *unused) {
    (void)unused;
    int err = 0;
    tb_pa_spec ss = { TB_PA_FLOAT32LE, 16000, 1 };
    // 20 ms fragments, so audio arrives as it is spoken rather than in seconds-long blocks.
    tb_pa_attr at = { UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, 16000 * 4 / 50 };
    void *s = pa.open(NULL, "Mochi", TB_PA_RECORD, NULL, "Dictation", &ss, NULL, &at, &err);
    if (!s) {
        if (err == TB_PA_ERR_ACCESS) {
            atomic_store(&mic_was_denied, 1);
            tb_set_err("the sound server refused the microphone");
        } else {
            tb_set_err("No microphone found, or no sound server (PulseAudio or PipeWire) is running");
        }
        atomic_store(&mic_stopped, 1);
        return NULL;
    }
    snprintf(mic_desc, sizeof mic_desc, "default input, 16 kHz, 1 channel");
    atomic_store(&mic_ready, 1);
    float chunk[320];
    while (!atomic_load(&mic_stop_req)) {
        if (pa.read(s, chunk, sizeof chunk, &err) < 0) { tb_set_err("the microphone stopped"); break; }
        pthread_mutex_lock(&mic_lock);
        if (mic_len + 320 > mic_cap) {
            size_t cap = mic_cap ? mic_cap * 2 : 16000 * 8;
            float *b = (float *)realloc(mic_buf, cap * sizeof(float));
            if (b) { mic_buf = b; mic_cap = cap; }
        }
        if (mic_len + 320 <= mic_cap) {
            memcpy(mic_buf + mic_len, chunk, sizeof chunk);
            mic_len += 320;
        }
        pthread_mutex_unlock(&mic_lock);
    }
    pa.close(s);
    atomic_store(&mic_stopped, 1);
    return NULL;
}

int32_t tb_mic_stop(void) {
    atomic_store(&mic_stop_req, 1);
    if (mic_thread_live) {
        pthread_join(mic_thread, NULL);
        mic_thread_live = 0;
    }
    mic_desc[0] = 0;
    atomic_store(&mic_stopped, 1);
    return 0;
}

int32_t tb_mic_start(void) {
    tb_err[0] = 0;
    atomic_store(&mic_was_denied, 0);
    tb_mic_stop();
    if (!pa_load()) {
        tb_set_err("the microphone needs PulseAudio or PipeWire (libpulse-simple.so.0)");
        return -1;
    }
    pthread_mutex_lock(&mic_lock);
    mic_len = 0;
    pthread_mutex_unlock(&mic_lock);
    atomic_store(&mic_stop_req, 0);
    atomic_store(&mic_ready, 0);
    atomic_store(&mic_stopped, 0);
    if (pthread_create(&mic_thread, NULL, mic_main, NULL) != 0) {
        atomic_store(&mic_stopped, 1);
        tb_set_err("cannot start the microphone thread");
        return -1;
    }
    mic_thread_live = 1;
    for (int i = 0; i < 300; i++) {
        if (atomic_load(&mic_ready)) return 0;
        if (atomic_load(&mic_stopped)) {
            tb_mic_stop();
            if (!tb_err[0]) tb_set_err("microphone access failed");
            return -1;
        }
        sleep_ms(10);
    }
    tb_set_err("microphone did not start");
    tb_mic_stop();
    return -1;
}

uint64_t tb_mic_name(uint8_t *dst, size_t len) {
    size_t n = strlen(mic_desc);
    if (n > len) n = len;
    memcpy(dst, mic_desc, n);
    return n;
}

static uint64_t mic_take(uint8_t *dst, size_t len) {
    pthread_mutex_lock(&mic_lock);
    size_t have = mic_len * sizeof(float);
    size_t n = have < len ? have : len;
    n -= n % sizeof(float);
    if (n > 0) {
        size_t frames = n / sizeof(float);
        memcpy(dst, mic_buf, n);
        memmove(mic_buf, mic_buf + frames, (mic_len - frames) * sizeof(float));
        mic_len -= frames;
    }
    pthread_mutex_unlock(&mic_lock);
    return n;
}

static int mic_drained(void) {
    pthread_mutex_lock(&mic_lock);
    int empty = mic_len == 0;
    pthread_mutex_unlock(&mic_lock);
    return empty;
}

uint64_t tb_mic_read(uint8_t *dst, size_t len) {
    for (int k = 0; k < 400; k++) {
        if (atomic_load(&mic_stopped) && mic_drained()) return UINT64_MAX;
        uint64_t n = mic_take(dst, len);
        if (n > 0) return n;
        if (atomic_load(&mic_stopped)) return UINT64_MAX;
        sleep_ms(5);
    }
    return 0;
}

// Non-blocking read for the UI thread: 0 when nothing is buffered yet, UINT64_MAX once stopped.
uint64_t tb_mic_poll(uint8_t *dst, size_t len) {
    if (atomic_load(&mic_stopped) && mic_drained()) return UINT64_MAX;
    return mic_take(dst, len);
}

// ---- cues ------------------------------------------------------------------------------------
// The two 70 ms tones of the Windows build, made in memory: rising when the microphone is live,
// falling when Mochi stops listening.

static void *cue_main(void *arg) {
    int rising = (int)(intptr_t)arg;
    const int rate = 22050, n = rate * 7 / 100;
    int16_t *pcm = (int16_t *)malloc((size_t)n * sizeof(int16_t));
    if (!pcm) return NULL;
    double phase = 0.0;
    for (int i = 0; i < n; i++) {
        double t = (double)i / n;
        double f = rising ? 660.0 + 330.0 * t : 990.0 - 330.0 * t;
        phase += 2.0 * 3.14159265358979 * f / rate;
        double fade = t < 0.15 ? t / 0.15 : (t > 0.6 ? (1.0 - t) / 0.4 : 1.0);
        pcm[i] = (int16_t)(sin(phase) * fade * 0.16 * 32767.0);
    }
    tb_pa_spec ss = { TB_PA_S16LE, (uint32_t)rate, 1 };
    int err = 0;
    void *s = pa.open(NULL, "Mochi", TB_PA_PLAYBACK, NULL, "Cue", &ss, NULL, NULL, &err);
    if (s) {
        pa.write(s, pcm, (size_t)n * sizeof(int16_t), &err);
        pa.drain(s, &err);
        pa.close(s);
    }
    free(pcm);
    return NULL;
}

// kind 0: listening started, 1: stopped.
int32_t ms_cue(int32_t kind) {
    if (kind < 0 || kind > 1) return -1;
    if (!pa_load()) return -1;
    pthread_t t;
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    int r = pthread_create(&t, &a, cue_main, (void *)(intptr_t)(kind == 0));
    pthread_attr_destroy(&a);
    return r == 0 ? 0 : -1;
}

// ---- virtual keyboard for paste --------------------------------------------------------------

#define TB_VKBD_NAME "Mochi virtual keyboard"
static pthread_mutex_t vk_lock = PTHREAD_MUTEX_INITIALIZER;
static int vk_fd = -1;
static uint64_t vk_made;

static int vk_open(void) {
    pthread_mutex_lock(&vk_lock);
    if (vk_fd < 0) {
        int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd >= 0) {
            static const int keys[] = { KEY_LEFTCTRL, KEY_LEFTSHIFT, KEY_V, KEY_INSERT, KEY_CAPSLOCK };
            ioctl(fd, UI_SET_EVBIT, EV_KEY);
            ioctl(fd, UI_SET_EVBIT, EV_SYN);
            for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) ioctl(fd, UI_SET_KEYBIT, keys[i]);
            struct uinput_setup us;
            memset(&us, 0, sizeof us);
            us.id.bustype = BUS_VIRTUAL;
            us.id.vendor = 0x1209;
            us.id.product = 0x6d63;
            us.id.version = 1;
            snprintf(us.name, UINPUT_MAX_NAME_SIZE, "%s", TB_VKBD_NAME);
            if (ioctl(fd, UI_DEV_SETUP, &us) == 0 && ioctl(fd, UI_DEV_CREATE) == 0) {
                vk_fd = fd;
                vk_made = now_ms();
            } else {
                close(fd);
            }
        }
    }
    int ok = vk_fd >= 0;
    pthread_mutex_unlock(&vk_lock);
    return ok;
}

static void vk_key(int code, int down) {
    struct input_event e[2];
    memset(e, 0, sizeof e);
    e[0].type = EV_KEY;
    e[0].code = (unsigned short)code;
    e[0].value = down;
    e[1].type = EV_SYN;
    e[1].code = SYN_REPORT;
    if (write(vk_fd, e, sizeof e) < 0) tb_set_err("the virtual keyboard dropped a key");
}

static void vk_tap(int code) {
    if (!vk_open()) return;
    pthread_mutex_lock(&vk_lock);
    vk_key(code, 1);
    vk_key(code, 0);
    pthread_mutex_unlock(&vk_lock);
}

// ---- talk keys -------------------------------------------------------------------------------
// The Windows state machine (win_input.c), fed by evdev. evdev only listens: Esc, Space and the
// paste-last keys also reach the app in front, and Caps Lock is toggled back after use.
// Poll codes: 1 start, 2 end, 3 cancel (Esc), 4 still listening, 5 paste last, 6 hands-free on,
// 7 copy last, 8 quiet cancel (another key was pressed with the talk keys), 9 open Mochi.

static pthread_mutex_t q_lock = PTHREAD_MUTEX_INITIALIZER;
static int32_t q_ev[32];
static int q_head, q_len;

static void q_push(int32_t ev) {
    pthread_mutex_lock(&q_lock);
    if (q_len < 32) {
        q_ev[(q_head + q_len) % 32] = ev;
        q_len++;
    }
    pthread_mutex_unlock(&q_lock);
}

static int32_t q_pop(void) {
    int32_t ev = 0;
    pthread_mutex_lock(&q_lock);
    if (q_len > 0) {
        ev = q_ev[q_head];
        q_head = (q_head + 1) % 32;
        q_len--;
    }
    pthread_mutex_unlock(&q_lock);
    return ev;
}

// Talk keys: 0 Ctrl+Super, 1 Right Ctrl, 2 Caps Lock.
static atomic_int tb_preset, tb_active, tb_locked, tb_mods;
static int tb_combo, tb_after_stop, tb_tapped, tb_space_held, tb_z_held, tb_x_held;
static uint64_t tb_down_at;
static int k_lctrl, k_rctrl, k_lmeta, k_rmeta, k_lalt, k_ralt, k_lshift, k_rshift, k_caps;

static int is_modifier(int code) {
    switch (code) {
    case KEY_LEFTCTRL: case KEY_RIGHTCTRL: case KEY_LEFTMETA: case KEY_RIGHTMETA:
    case KEY_LEFTALT: case KEY_RIGHTALT: case KEY_LEFTSHIFT: case KEY_RIGHTSHIFT: case KEY_CAPSLOCK:
        return 1;
    }
    return 0;
}

static int combo_now(void) {
    switch (atomic_load(&tb_preset)) {
    case 1: return k_rctrl;
    case 2: return k_caps;
    default: return (k_lctrl || k_rctrl) && (k_lmeta || k_rmeta);
    }
}

static void on_key(int code, int down) {
    int up = !down;
    switch (code) {
    case KEY_LEFTCTRL: k_lctrl = down; break;
    case KEY_RIGHTCTRL: k_rctrl = down; break;
    case KEY_LEFTMETA: k_lmeta = down; break;
    case KEY_RIGHTMETA: k_rmeta = down; break;
    case KEY_LEFTALT: k_lalt = down; break;
    case KEY_RIGHTALT: k_ralt = down; break;
    case KEY_LEFTSHIFT: k_lshift = down; break;
    case KEY_RIGHTSHIFT: k_rshift = down; break;
    case KEY_CAPSLOCK: k_caps = down; break;
    }
    atomic_store(&tb_mods, k_lctrl | k_rctrl | k_lmeta | k_rmeta | k_lalt | k_ralt | k_lshift | k_rshift);
    int combo = combo_now();
    int ctrl_super = (k_lctrl || k_rctrl) && (k_lmeta || k_rmeta);
    if (combo && !tb_combo) {
        tb_combo = 1;
        uint64_t now = now_ms();
        // A second press within half a second of a short tap starts hands-free, as in Wispr Flow.
        int twice = tb_tapped && now - tb_down_at < 500;
        tb_down_at = now;
        tb_tapped = 0;
        if (!atomic_load(&tb_active)) {
            atomic_store(&tb_active, 1);
            atomic_store(&tb_locked, twice);
            q_push(1);
            if (twice) q_push(6);
        } else if (atomic_load(&tb_locked)) {
            atomic_store(&tb_active, 0);
            atomic_store(&tb_locked, 0);
            tb_after_stop = 1;
            q_push(2);
        }
    } else if (!combo && tb_combo) {
        tb_combo = 0;
        tb_after_stop = 0;
        tb_tapped = now_ms() - tb_down_at < 300;
        if (atomic_load(&tb_active) && !atomic_load(&tb_locked)) {
            atomic_store(&tb_active, 0);
            q_push(2);
        }
        // Caps Lock toggled when it went down; toggle it back so talking never leaves it on.
        if (code == KEY_CAPSLOCK && atomic_load(&tb_preset) == 2) vk_tap(KEY_CAPSLOCK);
    }
    if (code == KEY_SPACE) {
        if (down && tb_combo && atomic_load(&tb_active) && !atomic_load(&tb_locked)) {
            atomic_store(&tb_locked, 1);
            tb_space_held = 1;
            q_push(6);
        } else if (down && ctrl_super && !tb_space_held && (atomic_load(&tb_preset) != 0 || tb_after_stop)) {
            // Ctrl + Super + Space is the hands-free shortcut whatever the talk key is.
            if (tb_after_stop) {
                tb_after_stop = 0;
            } else if (!atomic_load(&tb_active)) {
                atomic_store(&tb_active, 1);
                atomic_store(&tb_locked, 1);
                q_push(1);
                q_push(6);
            } else if (atomic_load(&tb_locked)) {
                atomic_store(&tb_active, 0);
                atomic_store(&tb_locked, 0);
                q_push(2);
            }
            tb_space_held = 1;
        } else if (up) {
            tb_space_held = 0;
        }
    } else if (code == KEY_ESC) {
        if (down && atomic_load(&tb_active)) {
            atomic_store(&tb_active, 0);
            atomic_store(&tb_locked, 0);
            q_push(3);
        }
    } else if (down && atomic_load(&tb_active) && !atomic_load(&tb_locked) && tb_combo && !is_modifier(code)) {
        // Another shortcut that uses the talk keys: drop this session quietly.
        atomic_store(&tb_active, 0);
        q_push(8);
    }
    int alt = k_lalt || k_ralt;
    int shift = k_lshift || k_rshift;
    if (code == KEY_Z) {
        if (down && alt && shift && !tb_z_held) { tb_z_held = 1; q_push(5); }
        if (up) tb_z_held = 0;
    }
    if (code == KEY_X) {
        if (down && alt && shift && !tb_x_held) { tb_x_held = 1; q_push(7); }
        if (up) tb_x_held = 0;
    }
}

#define TB_MAX_KBD 16
#define TB_BITS(n) (((n) + 8 * sizeof(unsigned long) - 1) / (8 * sizeof(unsigned long)))
#define TB_BIT(b, a) (((a)[(b) / (8 * sizeof(unsigned long))] >> ((b) % (8 * sizeof(unsigned long)))) & 1UL)

static pthread_t hook_thread;
static int hook_live;
static atomic_int hook_quit;
static int kbd_fd[TB_MAX_KBD];
static char kbd_path[TB_MAX_KBD][64];
static int kbd_n;

static int is_keyboard(int fd) {
    unsigned long ev[TB_BITS(EV_MAX + 1)];
    unsigned long keys[TB_BITS(KEY_MAX + 1)];
    memset(ev, 0, sizeof ev);
    memset(keys, 0, sizeof keys);
    if (ioctl(fd, EVIOCGBIT(0, sizeof ev), ev) < 0 || !TB_BIT(EV_KEY, ev)) return 0;
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) < 0) return 0;
    return TB_BIT(KEY_A, keys) && TB_BIT(KEY_Z, keys) && TB_BIT(KEY_SPACE, keys) && TB_BIT(KEY_LEFTCTRL, keys);
}

// Opens keyboards not open yet (they can be plugged in later). Returns how many it may not read.
static int scan_keyboards(void) {
    DIR *d = opendir("/dev/input");
    if (!d) return 0;
    int denied = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && kbd_n < TB_MAX_KBD) {
        if (strncmp(e->d_name, "event", 5) != 0) continue;
        char path[64];
        snprintf(path, sizeof path, "/dev/input/%.50s", e->d_name);
        int known = 0;
        for (int i = 0; i < kbd_n; i++) known |= strcmp(kbd_path[i], path) == 0;
        if (known) continue;
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) { if (errno == EACCES || errno == EPERM) denied++; continue; }
        char name[128];
        memset(name, 0, sizeof name);
        ioctl(fd, EVIOCGNAME(sizeof name - 1), name);
        if (strcmp(name, TB_VKBD_NAME) == 0 || !is_keyboard(fd)) { close(fd); continue; }
        kbd_fd[kbd_n] = fd;
        snprintf(kbd_path[kbd_n], sizeof kbd_path[kbd_n], "%s", path);
        kbd_n++;
    }
    closedir(d);
    return denied;
}

static void drop_keyboard(int i) {
    close(kbd_fd[i]);
    for (int k = i; k + 1 < kbd_n; k++) {
        kbd_fd[k] = kbd_fd[k + 1];
        memcpy(kbd_path[k], kbd_path[k + 1], sizeof kbd_path[k]);
    }
    kbd_n--;
}

static void *hook_main(void *unused) {
    (void)unused;
    uint64_t last_scan = now_ms();
    while (!atomic_load(&hook_quit)) {
        struct pollfd p[TB_MAX_KBD];
        int n = kbd_n;
        for (int i = 0; i < n; i++) { p[i].fd = kbd_fd[i]; p[i].events = POLLIN; p[i].revents = 0; }
        if (poll(p, (nfds_t)n, 200) > 0) {
            for (int i = n - 1; i >= 0; i--) {
                if (p[i].revents & (POLLERR | POLLHUP | POLLNVAL)) { drop_keyboard(i); continue; }
                if (!(p[i].revents & POLLIN)) continue;
                struct input_event ev[64];
                ssize_t got = read(kbd_fd[i], ev, sizeof ev);
                if (got < 0) { if (errno != EAGAIN && errno != EINTR) drop_keyboard(i); continue; }
                for (size_t k = 0; k < (size_t)got / sizeof ev[0]; k++) {
                    if (ev[k].type == EV_KEY && ev[k].value != 2) on_key(ev[k].code, ev[k].value == 1);
                }
            }
        }
        if (now_ms() - last_scan > 3000) {
            scan_keyboards();
            last_scan = now_ms();
        }
    }
    return NULL;
}

static void keys_up(void) {
    k_lctrl = k_rctrl = k_lmeta = k_rmeta = k_lalt = k_ralt = k_lshift = k_rshift = k_caps = 0;
    tb_combo = tb_after_stop = tb_tapped = tb_space_held = tb_z_held = tb_x_held = 0;
    atomic_store(&tb_mods, 0);
}

int32_t ms_hook_start(void) {
    if (hook_live) return 0;
    atomic_store(&tb_active, 0);
    atomic_store(&tb_locked, 0);
    keys_up();
    tb_down_at = 0;
    int denied = scan_keyboards();
    if (kbd_n == 0) {
        tb_set_err(denied ? "no permission to read the keyboard" : "no keyboard found");
        return -1;
    }
    vk_open();
    atomic_store(&hook_quit, 0);
    if (pthread_create(&hook_thread, NULL, hook_main, NULL) != 0) {
        while (kbd_n > 0) drop_keyboard(kbd_n - 1);
        return -1;
    }
    hook_live = 1;
    return 0;
}

int32_t ms_hook_stop(void) {
    if (!hook_live) return 0;
    atomic_store(&hook_quit, 1);
    pthread_join(hook_thread, NULL);
    hook_live = 0;
    while (kbd_n > 0) drop_keyboard(kbd_n - 1);
    return 0;
}

int32_t ms_hook_config(int32_t preset) {
    if (preset < 0 || preset > 2) preset = 0;
    atomic_store(&tb_preset, preset);
    return 0;
}

// End the running session from the app (hands-free time limit, stop button).
int32_t ms_hook_reset(void) {
    atomic_store(&tb_active, 0);
    atomic_store(&tb_locked, 0);
    return 0;
}

// A hands-free session the app started (a click on the bar).
int32_t ms_hook_lock(void) {
    atomic_store(&tb_active, 1);
    atomic_store(&tb_locked, 1);
    return 0;
}

int32_t ms_hook_poll(void) {
    int32_t ev = q_pop();
    if (ev) return ev;
    return atomic_load(&tb_active) ? 4 : 0;
}

// No tray icon on Linux: the bar's right-click opens the window, where Settings has Quit.
int32_t ms_tray_start(void) { return 0; }
int32_t ms_tray_stop(void) { return 0; }
int32_t ms_tray_state(int32_t bar_hidden) { (void)bar_hidden; return 0; }
int32_t ms_tray_menu(void) { q_push(9); return 0; }

// ---- clipboard and paste ---------------------------------------------------------------------

static int on_wayland(void) { const char *w = getenv("WAYLAND_DISPLAY"); return w && w[0]; }
static int on_x11(void) { const char *d = getenv("DISPLAY"); return d && d[0]; }

// `transient` has no Linux equivalent that every clipboard manager honors, so it is unused.
int32_t ms_clipboard_set(const uint8_t *s, size_t n, int32_t transient) {
    (void)transient;
    if (on_wayland()) {
        const char *copy[] = { "wl-copy", NULL };
        const char *clear[] = { "wl-copy", "--clear", NULL };
        if (run_io(n ? copy : clear, s, n, NULL, 0, 2000) == 0) return 0;
    }
    if (on_x11()) {
        const char *xclip[] = { "xclip", "-selection", "clipboard", "-in", NULL };
        const char *xsel[] = { "xsel", "--clipboard", "--input", NULL };
        if (run_io(xclip, s, n, NULL, 0, 2000) == 0) return 0;
        if (run_io(xsel, s, n, NULL, 0, 2000) == 0) return 0;
    }
    tb_set_err("cannot write the clipboard: install wl-clipboard (Wayland) or xclip (X11)");
    return -1;
}

uint64_t ms_clipboard_get(uint8_t *dst, size_t len) {
    long n = -1;
    if (on_wayland()) {
        const char *a[] = { "wl-paste", "--no-newline", "--type", "text/plain;charset=utf-8", NULL };
        const char *b[] = { "wl-paste", "--no-newline", "--type", "text", NULL };
        n = run_io(a, NULL, 0, dst, len, 1000);
        if (n < 0) n = run_io(b, NULL, 0, dst, len, 1000);
    }
    if (n < 0 && on_x11()) {
        const char *xclip[] = { "xclip", "-selection", "clipboard", "-out", NULL };
        const char *xsel[] = { "xsel", "--clipboard", "--output", NULL };
        n = run_io(xclip, NULL, 0, dst, len, 1000);
        if (n < 0) n = run_io(xsel, NULL, 0, dst, len, 1000);
    }
    return n > 0 ? (uint64_t)n : 0;
}

// ---- the clipboard around a paste ----
// What the clipboard held before a paste, to put back after it. wl-copy and xclip serve one type
// each, so Mochi keeps one: an image if there is one (PNG first), else the text, else the first
// other type (a file manager's copied files).
// ponytail: one type, so formatted text comes back plain; keeping every type needs Mochi to serve
// the selection itself (X11 SelectionRequest events, or a Wayland data source).
#define TB_CLIP_MAX (32u << 20)
static char tb_clip_type[128];  // "" for text
static uint8_t *tb_clip = NULL;
static long tb_clip_n = -1;     // -1: nothing saved

static void tb_clip_drop(void) {
    free(tb_clip);
    tb_clip = NULL;
    tb_clip_n = -1;
}

static int tb_text_type(const char *t) {
    return !strcmp(t, "text/plain;charset=utf-8") || !strcmp(t, "UTF8_STRING") || !strcmp(t, "text/plain") ||
           !strcmp(t, "TEXT") || !strcmp(t, "STRING");
}

// Saves the clipboard, replacing an earlier save. Returns 1 when it kept something, 0 for an empty
// clipboard, -1 when what it holds is too big or cannot be read.
int32_t ms_clip_save(void) {
    tb_clip_drop();
    char types[8192];
    long tn = -1;
    if (on_wayland()) {
        const char *a[] = { "wl-paste", "--list-types", NULL };
        tn = run_io(a, NULL, 0, (uint8_t *)types, sizeof types - 1, 1000);
    }
    if (tn < 0 && on_x11()) {
        const char *a[] = { "xclip", "-selection", "clipboard", "-t", "TARGETS", "-out", NULL };
        tn = run_io(a, NULL, 0, (uint8_t *)types, sizeof types - 1, 1000);
    }
    types[tn > 0 ? tn : 0] = 0;
    const char *png = NULL, *image = NULL, *other = NULL;
    int text = 0;
    char *keep = NULL;
    for (char *t = strtok_r(types, "\n", &keep); t; t = strtok_r(NULL, "\n", &keep)) {
        if (!strcmp(t, "image/png")) png = t;
        else if (!strncmp(t, "image/", 6)) { if (!image) image = t; }
        else if (tb_text_type(t)) text = 1;
        else if (!other && strcmp(t, "TARGETS") && strcmp(t, "TIMESTAMP") && strcmp(t, "MULTIPLE") && strcmp(t, "SAVE_TARGETS")) other = t;
    }
    const char *pick = png ? png : image ? image : text ? "" : other;
    tb_clip_type[0] = 0;
    if (!pick) { tb_clip_n = 0; return 0; }  // empty: putting it back clears the clipboard
    if (strlen(pick) >= sizeof tb_clip_type) return -1;
    strcpy(tb_clip_type, pick);
    tb_clip = (uint8_t *)malloc(TB_CLIP_MAX);
    if (!tb_clip) return -1;
    long n = -1;
    if (!pick[0]) n = (long)ms_clipboard_get(tb_clip, TB_CLIP_MAX);
    else {
        if (on_wayland()) {
            const char *a[] = { "wl-paste", "--type", pick, NULL };
            n = run_io(a, NULL, 0, tb_clip, TB_CLIP_MAX, 2000);
        }
        if (n < 0 && on_x11()) {
            const char *a[] = { "xclip", "-selection", "clipboard", "-t", pick, "-out", NULL };
            n = run_io(a, NULL, 0, tb_clip, TB_CLIP_MAX, 2000);
        }
    }
    if (n < 0 || n >= (long)TB_CLIP_MAX) { tb_clip_drop(); return -1; }
    tb_clip_n = n;
    return 1;
}

// Puts the saved clipboard back and forgets it. `transient` is unused, as in ms_clipboard_set.
int32_t ms_clip_restore(int32_t transient) {
    if (tb_clip_n < 0) return -1;
    int32_t r = -1;
    if (!tb_clip_type[0]) r = ms_clipboard_set(tb_clip, (size_t)tb_clip_n, transient);
    else {
        if (on_wayland()) {
            const char *a[] = { "wl-copy", "--type", tb_clip_type, NULL };
            if (run_io(a, tb_clip, (size_t)tb_clip_n, NULL, 0, 2000) == 0) r = 0;
        }
        if (r < 0 && on_x11()) {
            const char *a[] = { "xclip", "-selection", "clipboard", "-t", tb_clip_type, "-in", NULL };
            if (run_io(a, tb_clip, (size_t)tb_clip_n, NULL, 0, 2000) == 0) r = 0;
        }
    }
    tb_clip_drop();
    return r;
}

// Forgets the saved clipboard: the user copied something new after the paste.
int32_t ms_clip_forget(void) {
    tb_clip_drop();
    return 0;
}

// Waits until the keys the user was holding are up, so Ctrl+V does not arrive as Ctrl+Super+V.
static void wait_mods(void) {
    for (int i = 0; i < 100 && atomic_load(&tb_mods); i++) sleep_ms(20);
}

int32_t ms_paste(void) {
    wait_mods();
    if (vk_open()) {
        uint64_t age = now_ms() - vk_made;
        if (age < 300) sleep_ms((int)(300 - age));  // a new device needs a moment to be picked up
        pthread_mutex_lock(&vk_lock);
        vk_key(KEY_LEFTCTRL, 1);
        vk_key(KEY_V, 1);
        pthread_mutex_unlock(&vk_lock);
        sleep_ms(30);
        pthread_mutex_lock(&vk_lock);
        vk_key(KEY_V, 0);
        vk_key(KEY_LEFTCTRL, 0);
        pthread_mutex_unlock(&vk_lock);
        sleep_ms(50);
        return 0;
    }
    // Without /dev/uinput: wtype on wlroots compositors, xdotool on X11.
    if (on_wayland()) {
        const char *a[] = { "wtype", "-M", "ctrl", "v", "-m", "ctrl", NULL };
        if (run_io(a, NULL, 0, NULL, 0, 2000) == 0) return 0;
    }
    if (on_x11()) {
        const char *a[] = { "xdotool", "key", "--clearmodifiers", "ctrl+v", NULL };
        if (run_io(a, NULL, 0, NULL, 0, 2000) == 0) return 0;
    }
    tb_set_err("cannot paste: Mochi needs /dev/uinput (see the install notes), wtype or xdotool");
    return -1;
}

// Wayland does not tell other programs which window is in front.
uint64_t ms_foreground_app(uint8_t *dst, size_t len) { (void)dst; (void)len; return 0; }

// ---- files, folders, settings ----------------------------------------------------------------

uint64_t ms_exe_path(uint8_t *dst, size_t len) {
    ssize_t n = readlink("/proc/self/exe", (char *)dst, len);
    return n > 0 && (size_t)n < len ? (uint64_t)n : 0;
}

// Shows a folder in the file manager. Only a directory: nothing here can start a program.
int32_t ms_open_folder(const uint8_t *s, size_t n) {
    char path[4096];
    if (n == 0 || n >= sizeof path || memchr(s, 0, n)) return -1;
    memcpy(path, s, n);
    path[n] = 0;
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
    const char *a[] = { "xdg-open", path, NULL };
    return spawn_detached(a);
}

// The desktop's sound settings, for either page the app asks for: Linux has no separate
// microphone privacy switch for native apps.
int32_t ms_open_settings(int32_t which) {
    (void)which;
    const char *gnome[] = { "gnome-control-center", "sound", NULL };
    const char *kde[] = { "systemsettings", "kcm_pulseaudio", NULL };
    const char *pavu[] = { "pavucontrol", NULL };
    if (spawn_detached(gnome) == 0 || spawn_detached(kde) == 0 || spawn_detached(pavu) == 0) return 0;
    return -1;
}

// Writes `len` bytes to `path` through `path.tmp`, readable by this user only.
static int write_private(const char *path, const uint8_t *data, size_t len) {
    char tmp[4200];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) return -1;
    int ok = fchmod(fd, 0600) == 0;
    size_t off = 0;
    while (ok && off < len) {
        ssize_t w = write(fd, data + off, len - off);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) ok = 0;
        else off += (size_t)w;
    }
    if (ok) ok = fsync(fd) == 0;
    close(fd);
    if (ok) ok = rename(tmp, path) == 0;
    if (!ok) unlink(tmp);
    return ok ? 0 : -1;
}

static int copy_path(char *dst, size_t cap, const uint8_t *s, size_t n) {
    if (n == 0 || n >= cap || memchr(s, 0, n)) return -1;
    memcpy(dst, s, n);
    dst[n] = 0;
    return 0;
}

// The AI formatting key, in the file at `path`, mode 0600.
int32_t ms_secret_put(const uint8_t *p, size_t pn, const uint8_t *data, size_t n) {
    char path[4096];
    if (copy_path(path, sizeof path, p, pn) != 0 || n == 0 || n > 8192) return -1;
    return write_private(path, data, n);
}

// The key in `path`; UINT64_MAX when there is none, or the file is another user's or readable by others.
uint64_t ms_secret_get(const uint8_t *p, size_t pn, uint8_t *dst, size_t len) {
    char path[4096];
    if (copy_path(path, sizeof path, p, pn) != 0) return UINT64_MAX;
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return UINT64_MAX;
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_uid != getuid() || (st.st_mode & 077) != 0 || (uint64_t)st.st_size > len) {
        close(fd);
        return UINT64_MAX;
    }
    size_t got = 0;
    while (got < len) {
        ssize_t r = read(fd, dst + got, len - got);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        got += (size_t)r;
    }
    close(fd);
    return got > 0 ? (uint64_t)got : UINT64_MAX;
}

int32_t ms_secret_del(const uint8_t *p, size_t pn) {
    char path[4096];
    if (copy_path(path, sizeof path, p, pn) != 0) return -1;
    return unlink(path) == 0 || errno == ENOENT ? 0 : -1;
}

// ---- start at login: XDG autostart -----------------------------------------------------------

static int autostart_file(char *out, size_t cap) {
    const char *cfg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    int n;
    if (cfg && cfg[0] == '/') n = snprintf(out, cap, "%s/autostart/mochi.desktop", cfg);
    else if (home && home[0] == '/') n = snprintf(out, cap, "%s/.config/autostart/mochi.desktop", home);
    else return -1;
    return n > 0 && (size_t)n < cap ? 0 : -1;
}

// Started with --background, so it comes up as the bar, without the window.
int32_t ms_autostart(int32_t on, const uint8_t *path, size_t n) {
    char file[4200];
    if (autostart_file(file, sizeof file) != 0) return -1;
    if (!on) return unlink(file) == 0 || errno == ENOENT ? 0 : -1;
    if (n == 0 || n > 4000 || memchr(path, 0, n)) return -1;
    // Desktop Entry quoting: the path in double quotes, with " ` $ and \ escaped.
    char exec[8200];
    size_t k = 0;
    exec[k++] = '"';
    for (size_t i = 0; i < n; i++) {
        char c = (char)path[i];
        if (c == '"' || c == '`' || c == '$' || c == '\\') exec[k++] = '\\';
        exec[k++] = c;
    }
    exec[k++] = '"';
    exec[k] = 0;
    char body[8600];
    int len = snprintf(body, sizeof body,
        "[Desktop Entry]\nType=Application\nName=Mochi\nComment=Talk, Mochi types\n"
        "Exec=%s --background\nIcon=mochi\nTerminal=false\nX-GNOME-Autostart-enabled=true\n", exec);
    if (len <= 0 || (size_t)len >= sizeof body) return -1;
    char dir[4200];
    snprintf(dir, sizeof dir, "%s", file);
    char *slash = strrchr(dir, '/');
    if (!slash) return -1;
    *slash = 0;
    char *parent = strrchr(dir, '/');
    if (parent) {
        *parent = 0;
        mkdir(dir, 0700);  // ~/.config, if missing
        *parent = '/';
    }
    if (mkdir(dir, 0700) != 0 && errno != EEXIST) return -1;
    return write_private(file, (const uint8_t *)body, (size_t)len);
}

int32_t ms_autostart_on(void) {
    char file[4200];
    if (autostart_file(file, sizeof file) != 0) return 0;
    return access(file, F_OK) == 0 ? 1 : 0;
}

// No Linux build wrote an entry without --background, so there is nothing to upgrade.
int32_t ms_autostart_upgrade(const uint8_t *path, size_t n) { (void)path; (void)n; return 0; }
