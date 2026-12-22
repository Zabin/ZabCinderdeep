// Thin C wrapper around libmgba so Python (ctypes) can drive a GBA ROM headless.
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/config.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

static void quiet_log(struct mLogger* l, int cat, enum mLogLevel lvl, const char* fmt, va_list a) {
    (void)l; (void)cat; (void)lvl; (void)fmt; (void)a;
}
static struct mLogger quiet = { .log = quiet_log, .filter = NULL };

typedef struct { struct mCore* core; color_t* vbuf; unsigned w, h; } Emu;

Emu* emu_open(const char* path) {
    mLogSetDefaultLogger(&quiet);
    Emu* e = calloc(1, sizeof(Emu));
    e->core = mCoreFind(path);
    if (!e->core) { free(e); return NULL; }
    if (!e->core->init(e->core)) { free(e); return NULL; }
    mCoreInitConfig(e->core, NULL);
    e->core->desiredVideoDimensions(e->core, &e->w, &e->h);
    e->vbuf = calloc(e->w * e->h, sizeof(color_t));
    e->core->setVideoBuffer(e->core, e->vbuf, e->w);
    e->core->setAudioBufferSize(e->core, 2048);
    if (!mCoreLoadFile(e->core, path)) { free(e->vbuf); free(e); return NULL; }
    e->core->reset(e->core);
    return e;
}
void emu_close(Emu* e) { if (!e) return; e->core->deinit(e->core); free(e->vbuf); free(e); }
void emu_reset(Emu* e) { e->core->reset(e->core); }
void emu_set_keys(Emu* e, uint32_t k) { e->core->setKeys(e->core, k); }
static void drain_audio(Emu* e) {
    for (int ch = 0; ch < 2; ++ch) {
        struct blip_t* b = e->core->getAudioChannel(e->core, ch);
        if (b) { extern int blip_samples_avail(const struct blip_t*); extern void blip_clear(struct blip_t*); blip_clear(b); }
    }
}
void emu_run(Emu* e, int frames) { for (int i = 0; i < frames; ++i) { e->core->runFrame(e->core); } drain_audio(e); }
uint32_t emu_frame(Emu* e) { return e->core->frameCounter(e->core); }
uint32_t emu_read8(Emu* e, uint32_t a) { return e->core->busRead8(e->core, a); }
void emu_read(Emu* e, uint32_t a, uint8_t* out, int n) { for (int i = 0; i < n; ++i) out[i] = (uint8_t)e->core->busRead8(e->core, a + i); }
void emu_write8(Emu* e, uint32_t a, uint8_t v) { e->core->rawWrite8(e->core, a, -1, v); }
size_t emu_state_size(Emu* e) { return e->core->stateSize(e->core); }
int emu_save_state(Emu* e, void* buf) { return e->core->saveState(e->core, buf); }
int emu_load_state(Emu* e, const void* buf) { return e->core->loadState(e->core, buf); }
unsigned emu_width(Emu* e) { return e->w; }
unsigned emu_height(Emu* e) { return e->h; }
// Copies the frame as RGBX8888 (4 bytes per pixel).
void emu_pixels(Emu* e, uint8_t* out) {
    for (unsigned i = 0; i < e->w * e->h; ++i) {
        color_t c = e->vbuf[i];
#ifdef COLOR_16_BIT
        out[i*4+0] = (c & 0x1F) << 3; out[i*4+1] = ((c >> 5) & 0x1F) << 3; out[i*4+2] = ((c >> 10) & 0x1F) << 3;
#else
        out[i*4+0] = c & 0xFF; out[i*4+1] = (c >> 8) & 0xFF; out[i*4+2] = (c >> 16) & 0xFF;
#endif
        out[i*4+3] = 255;
    }
}
