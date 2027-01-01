// Windows stand-in for metal_bridge.m. Metal calls fail so the CPU path runs.
// Microphone capture uses WASAPI, converted to 16 kHz mono float32.
// Keep this file aligned with engine/win_bridge.c.
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "metal_bridge.h"

static const char metal_msg[] = "Metal is only available on macOS; use the CPU decoder on Windows";
static char tb_err[256];

static void tb_set_err(const char *s) {
    size_t n = strlen(s);
    if (n >= sizeof(tb_err)) n = sizeof(tb_err) - 1;
    memcpy(tb_err, s, n);
    tb_err[n] = 0;
}

uint64_t tb_last_error(uint8_t *buf, size_t len) {
    const char *msg = tb_err[0] ? tb_err : metal_msg;
    size_t n = strlen(msg);
    n = n < len ? n : len;
    memcpy(buf, msg, n);
    return n;
}
int32_t tb_device_open(uint64_t *a, uint64_t *b) { (void)a; (void)b; tb_set_err(metal_msg); return -1; }
uint64_t tb_device_name(uint64_t d, uint8_t *b, size_t l) { (void)d; (void)b; (void)l; return 0; }
int32_t tb_buffer_new(uint64_t d, uint64_t l, uint64_t *o) { (void)d; (void)l; (void)o; return -1; }
int32_t tb_buffer_write(uint64_t b, uint64_t o, const uint8_t *s, size_t l) { (void)b; (void)o; (void)s; (void)l; return -1; }
int32_t tb_buffer_read(uint64_t b, uint64_t o, uint8_t *d, size_t l) { (void)b; (void)o; (void)d; (void)l; return -1; }
int32_t tb_library_new(uint64_t d, const uint8_t *s, size_t l, uint64_t *o) { (void)d; (void)s; (void)l; (void)o; return -1; }
int32_t tb_pipeline_new(uint64_t d, uint64_t l, const uint8_t *n, size_t nl, const uint32_t *c, size_t nc, uint64_t *o) {
    (void)d; (void)l; (void)n; (void)nl; (void)c; (void)nc; (void)o; return -1;
}
int32_t tb_cb_begin(uint64_t q, uint64_t *a, uint64_t *b) { (void)q; (void)a; (void)b; return -1; }
int32_t tb_enc_pipeline(uint64_t e, uint64_t p) { (void)e; (void)p; return -1; }
int32_t tb_enc_buffer(uint64_t e, uint32_t i, uint64_t b, uint64_t o) { (void)e; (void)i; (void)b; (void)o; return -1; }
int32_t tb_enc_u32s(uint64_t e, uint32_t i, const uint32_t *s, size_t n) { (void)e; (void)i; (void)s; (void)n; return -1; }
int32_t tb_enc_dispatch(uint64_t e, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t f, uint32_t g) {
    (void)e; (void)a; (void)b; (void)c; (void)d; (void)f; (void)g; return -1;
}
int32_t tb_cb_commit(uint64_t c, uint64_t e) { (void)c; (void)e; return -1; }
int32_t tb_cb_wait(uint64_t c, uint64_t *a, uint64_t *b) { (void)c; (void)a; (void)b; return -1; }
void tb_release(uint64_t h) { (void)h; }

uint64_t tb_term_cols(void) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(h, &info)) {
        int cols = info.srWindow.Right - info.srWindow.Left + 1;
        if (cols > 0) return (uint64_t)cols;
    }
    return 80;
}

// ---- microphone: default WASAPI capture, 16 kHz mono float32 ----

static const GUID tb_CLSID_MMDeviceEnumerator = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const GUID tb_IID_IMMDeviceEnumerator = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const GUID tb_IID_IAudioClient = {0x1CB9AD4C, 0xDBFA, 0x4c32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const GUID tb_IID_IAudioCaptureClient = {0xC8ADBD64, 0xE71E, 0x48a0, {0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17}};
static const GUID tb_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT = {0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
static const GUID tb_KSDATAFORMAT_SUBTYPE_PCM = {0x00000001, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};

static CRITICAL_SECTION tb_mic_lock;
static int tb_mic_lock_ready;
static HANDLE tb_mic_thread;
static HANDLE tb_mic_stop_ev;
static volatile LONG tb_mic_stopped;
static float *tb_mic_buf;
static size_t tb_mic_len;
static size_t tb_mic_cap;
static char tb_mic_desc[192];
static UINT32 tb_src_rate;
static UINT32 tb_src_ch;
static int tb_src_float;
static int tb_src_bits;
static float *tb_src_fifo;
static size_t tb_src_fifo_len;
static size_t tb_src_fifo_cap;
static double tb_src_pos;

static void tb_mic_lock_init(void) {
    if (!tb_mic_lock_ready) {
        InitializeCriticalSection(&tb_mic_lock);
        tb_mic_lock_ready = 1;
    }
}

static int tb_grow_f32(float **buf, size_t *cap, size_t need) {
    if (need <= *cap) return 0;
    size_t ncap = *cap ? *cap : 4096;
    while (ncap < need) ncap *= 2;
    float *nbuf = (float *)realloc(*buf, ncap * sizeof(float));
    if (!nbuf) return -1;
    *buf = nbuf;
    *cap = ncap;
    return 0;
}

static void tb_push_out(const float *x, size_t n) {
    EnterCriticalSection(&tb_mic_lock);
    if (tb_grow_f32(&tb_mic_buf, &tb_mic_cap, tb_mic_len + n) == 0) {
        memcpy(tb_mic_buf + tb_mic_len, x, n * sizeof(float));
        tb_mic_len += n;
    }
    LeaveCriticalSection(&tb_mic_lock);
}

static float tb_sample_at(const BYTE *data, UINT32 frame, UINT32 ch, int is_float, int bits) {
    if (is_float) {
        const float *f = (const float *)data;
        return f[frame * tb_src_ch + ch];
    }
    if (bits == 16) {
        const int16_t *s = (const int16_t *)data;
        return (float)s[frame * tb_src_ch + ch] / 32768.0f;
    }
    if (bits == 32) {
        const int32_t *s = (const int32_t *)data;
        return (float)s[frame * tb_src_ch + ch] / 2147483648.0f;
    }
    return 0.0f;
}

static void tb_ingest(const BYTE *data, UINT32 frames, DWORD flags) {
    if (tb_grow_f32(&tb_src_fifo, &tb_src_fifo_cap, tb_src_fifo_len + frames) != 0) return;
    for (UINT32 i = 0; i < frames; i++) {
        float m = 0.0f;
        if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT) && data) {
            for (UINT32 c = 0; c < tb_src_ch; c++) m += tb_sample_at(data, i, c, tb_src_float, tb_src_bits);
            m /= (float)tb_src_ch;
        }
        tb_src_fifo[tb_src_fifo_len++] = m;
    }
    double step = (double)tb_src_rate / 16000.0;
    float out[512];
    size_t nout = 0;
    while (tb_src_pos + 1.0 < (double)tb_src_fifo_len) {
        size_t i = (size_t)tb_src_pos;
        double f = tb_src_pos - (double)i;
        float s = (float)((1.0 - f) * tb_src_fifo[i] + f * tb_src_fifo[i + 1]);
        out[nout++] = s;
        if (nout == 512) {
            tb_push_out(out, nout);
            nout = 0;
        }
        tb_src_pos += step;
    }
    if (nout) tb_push_out(out, nout);
    size_t drop = (size_t)tb_src_pos;
    if (drop > 0 && drop <= tb_src_fifo_len) {
        memmove(tb_src_fifo, tb_src_fifo + drop, (tb_src_fifo_len - drop) * sizeof(float));
        tb_src_fifo_len -= drop;
        tb_src_pos -= (double)drop;
    }
}

static int tb_format_info(WAVEFORMATEX *fmt, int *is_float, int *bits) {
    *is_float = 0;
    *bits = fmt->wBitsPerSample;
    if (fmt->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
        *is_float = 1;
        return 0;
    }
    if (fmt->wFormatTag == WAVE_FORMAT_PCM) return 0;
    if (fmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE) {
        WAVEFORMATEXTENSIBLE *ext = (WAVEFORMATEXTENSIBLE *)fmt;
        if (IsEqualGUID(&ext->SubFormat, &tb_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT)) {
            *is_float = 1;
            return 0;
        }
        if (IsEqualGUID(&ext->SubFormat, &tb_KSDATAFORMAT_SUBTYPE_PCM)) return 0;
    }
    return -1;
}

// Set when Windows refused the microphone (Settings > Privacy & security > Microphone), so the app
// can offer that page instead of a sound-device fix.
static volatile LONG tb_mic_was_denied = 0;
int32_t tb_mic_denied(void) { return tb_mic_was_denied ? 1 : 0; }

static int tb_mic_refused(HRESULT hr) {
    if (hr != E_ACCESSDENIED) return 0;
    InterlockedExchange(&tb_mic_was_denied, 1);
    tb_set_err("Windows is blocking microphone access for desktop apps");
    return 1;
}

static DWORD WINAPI tb_mic_thread_main(LPVOID unused) {
    (void)unused;
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    int com = SUCCEEDED(hr);
    IMMDeviceEnumerator *enumer = NULL;
    IMMDevice *dev = NULL;
    IAudioClient *client = NULL;
    IAudioCaptureClient *cap = NULL;
    WAVEFORMATEX *fmt = NULL;
    hr = CoCreateInstance(&tb_CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, &tb_IID_IMMDeviceEnumerator, (void **)&enumer);
    if (FAILED(hr)) { tb_set_err("cannot open the Windows audio enumerator"); goto done; }
    hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(enumer, eCapture, eConsole, &dev);
    if (FAILED(hr)) { tb_set_err("No microphone found"); goto done; }
    hr = IMMDevice_Activate(dev, &tb_IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&client);
    if (FAILED(hr)) { if (!tb_mic_refused(hr)) tb_set_err("cannot activate the microphone"); goto done; }
    hr = IAudioClient_GetMixFormat(client, &fmt);
    if (FAILED(hr) || !fmt) { tb_set_err("cannot read the microphone format"); goto done; }
    if (tb_format_info(fmt, &tb_src_float, &tb_src_bits) != 0) {
        tb_set_err("unsupported microphone sample format");
        goto done;
    }
    tb_src_rate = fmt->nSamplesPerSec;
    tb_src_ch = fmt->nChannels ? fmt->nChannels : 1;
    hr = IAudioClient_Initialize(client, AUDCLNT_SHAREMODE_SHARED, 0, 10000000, 0, fmt, NULL);
    if (FAILED(hr)) { if (!tb_mic_refused(hr)) tb_set_err("cannot initialize WASAPI capture"); goto done; }
    hr = IAudioClient_GetService(client, &tb_IID_IAudioCaptureClient, (void **)&cap);
    if (FAILED(hr)) { tb_set_err("cannot open the WASAPI capture client"); goto done; }
    hr = IAudioClient_Start(client);
    if (FAILED(hr)) { if (!tb_mic_refused(hr)) tb_set_err("cannot start the microphone"); goto done; }
    _snprintf(tb_mic_desc, sizeof(tb_mic_desc), "default input, %.0f kHz, %u channel%s",
              tb_src_rate / 1000.0, tb_src_ch, tb_src_ch == 1 ? "" : "s");
    while (WaitForSingleObject(tb_mic_stop_ev, 10) == WAIT_TIMEOUT) {
        UINT32 packet = 0;
        hr = IAudioCaptureClient_GetNextPacketSize(cap, &packet);
        if (FAILED(hr)) break;
        while (packet > 0) {
            BYTE *data = NULL;
            UINT32 frames = 0;
            DWORD flags = 0;
            hr = IAudioCaptureClient_GetBuffer(cap, &data, &frames, &flags, NULL, NULL);
            if (FAILED(hr)) break;
            tb_ingest(data, frames, flags);
            IAudioCaptureClient_ReleaseBuffer(cap, frames);
            hr = IAudioCaptureClient_GetNextPacketSize(cap, &packet);
            if (FAILED(hr)) break;
        }
    }
    IAudioClient_Stop(client);
done:
    if (fmt) CoTaskMemFree(fmt);
    if (cap) IAudioCaptureClient_Release(cap);
    if (client) IAudioClient_Release(client);
    if (dev) IMMDevice_Release(dev);
    if (enumer) IMMDeviceEnumerator_Release(enumer);
    if (com) CoUninitialize();
    InterlockedExchange(&tb_mic_stopped, 1);
    return 0;
}

static BOOL WINAPI tb_mic_ctrl(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT || type == CTRL_CLOSE_EVENT) {
        InterlockedExchange(&tb_mic_stopped, 1);
        if (tb_mic_stop_ev) SetEvent(tb_mic_stop_ev);
        return TRUE;
    }
    return FALSE;
}

int32_t tb_mic_start(void) {
    tb_err[0] = 0;
    InterlockedExchange(&tb_mic_was_denied, 0);
    tb_mic_lock_init();
    tb_mic_stop();
    tb_mic_stop_ev = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (!tb_mic_stop_ev) { tb_set_err("cannot create the microphone stop event"); return -1; }
    tb_mic_len = 0;
    tb_src_fifo_len = 0;
    tb_src_pos = 0.0;
    InterlockedExchange(&tb_mic_stopped, 0);
    SetConsoleCtrlHandler(tb_mic_ctrl, TRUE);
    tb_mic_thread = CreateThread(NULL, 0, tb_mic_thread_main, NULL, 0, NULL);
    if (!tb_mic_thread) { tb_set_err("cannot start the microphone thread"); return -1; }
    for (int i = 0; i < 200; i++) {
        if (tb_mic_desc[0]) return 0;
        if (tb_mic_stopped) {
            tb_mic_stop();
            if (!tb_err[0]) tb_set_err("microphone access failed");
            return -1;
        }
        Sleep(10);
    }
    if (!tb_mic_desc[0]) {
        tb_set_err("microphone did not start");
        tb_mic_stop();
        return -1;
    }
    return 0;
}

uint64_t tb_mic_name(uint8_t *dst, size_t len) {
    size_t n = strlen(tb_mic_desc);
    if (n > len) n = len;
    memcpy(dst, tb_mic_desc, n);
    return n;
}

uint64_t tb_mic_read(uint8_t *dst, size_t len) {
    tb_mic_lock_init();
    for (int k = 0; k < 400; k++) {
        if (tb_mic_stopped && tb_mic_len == 0) return UINT64_MAX;
        EnterCriticalSection(&tb_mic_lock);
        size_t have = tb_mic_len * sizeof(float);
        size_t n = have < len ? have : len;
        n -= n % sizeof(float);
        if (n > 0) {
            memcpy(dst, tb_mic_buf, n);
            size_t frames = n / sizeof(float);
            memmove(tb_mic_buf, tb_mic_buf + frames, (tb_mic_len - frames) * sizeof(float));
            tb_mic_len -= frames;
        }
        LeaveCriticalSection(&tb_mic_lock);
        if (n > 0) return n;
        if (tb_mic_stopped) return UINT64_MAX;
        Sleep(5);
    }
    return 0;
}

// Non-blocking read for the UI thread: 0 when nothing is buffered yet, UINT64_MAX once stopped.
uint64_t tb_mic_poll(uint8_t *dst, size_t len) {
    tb_mic_lock_init();
    if (tb_mic_stopped && tb_mic_len == 0) return UINT64_MAX;
    EnterCriticalSection(&tb_mic_lock);
    size_t have = tb_mic_len * sizeof(float);
    size_t n = have < len ? have : len;
    n -= n % sizeof(float);
    if (n > 0) {
        memcpy(dst, tb_mic_buf, n);
        size_t frames = n / sizeof(float);
        memmove(tb_mic_buf, tb_mic_buf + frames, (tb_mic_len - frames) * sizeof(float));
        tb_mic_len -= frames;
    }
    LeaveCriticalSection(&tb_mic_lock);
    return n;
}

int32_t tb_mic_stop(void) {
    if (tb_mic_stop_ev) SetEvent(tb_mic_stop_ev);
    if (tb_mic_thread) {
        WaitForSingleObject(tb_mic_thread, 2000);
        CloseHandle(tb_mic_thread);
        tb_mic_thread = NULL;
    }
    if (tb_mic_stop_ev) {
        CloseHandle(tb_mic_stop_ev);
        tb_mic_stop_ev = NULL;
    }
    SetConsoleCtrlHandler(tb_mic_ctrl, FALSE);
    tb_mic_desc[0] = 0;
    InterlockedExchange(&tb_mic_stopped, 1);
    return 0;
}
