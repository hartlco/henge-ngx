#include "virtio_snd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CTLQ 0
#define EVENTQ 1
#define TXQ 2
#define RXQ 3

/* request codes */
#define R_JACK_INFO 1
#define R_JACK_REMAP 2
#define R_PCM_INFO 0x0100
#define R_PCM_SET_PARAMS 0x0101
#define R_PCM_PREPARE 0x0102
#define R_PCM_RELEASE 0x0103
#define R_PCM_START 0x0104
#define R_PCM_STOP 0x0105
#define R_CHMAP_INFO 0x0200
/* status codes */
#define S_OK 0x8000
#define S_BAD_MSG 0x8001
#define S_NOT_SUPP 0x8002

#define CHMAP_FL 3
#define CHMAP_FR 4

static int logging(void) {
    static int on = -1;
    if (on < 0) on = getenv("HV_SND_LOG") != NULL;
    return on;
}

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static unsigned format_bytes(unsigned f) {
    return f == HV_VSND_FMT_S16 ? 2 : 4;
}

static uint32_t readable(const HvVirtqElem *e) {
    uint32_t n = 0;
    for (int i = 0; i < e->nseg; i++)
        if (!e->seg[i].write) n += e->seg[i].len;
    return n;
}

static void put32(uint8_t *p, uint32_t v) {
    memcpy(p, &v, 4);
}

/* PCM stream 1 is clocked even when the user has muted the iPad, or iOS
   hasn't authorized the mic. Do not make a guest CPU wait for Core Audio. */
static void mic_rate(HvVirtioSnd *d, unsigned hz) {
    atomic_store(&d->mic.rate, hz);
    atomic_fetch_add(&d->mic.epoch, 1);
}

void hv_virtio_snd_mic_token(HvVirtioSnd *d, uint64_t token) {
    atomic_store(&d->mic.token, token);
    atomic_fetch_add(&d->mic.epoch, 1);
}

static void mic_sync(HvMicBuffer *m) {
    unsigned epoch = atomic_load(&m->epoch);
    if (epoch != m->seen) {
        m->seen = epoch;
        m->head = m->tail = 0;
        m->phase = 0;
        m->primed = 0;
    }
}

/* One native-rate float channel from the iPad. Preserve the fractional
   position across callbacks, including a change from 48 to 44.1 kHz. */
void hv_virtio_snd_mic_feed(HvVirtioSnd *d, uint64_t token, const float *pcm, unsigned frames, double hz) {
    HvMicBuffer *m = &d->mic;
    if (!token || !pcm || !(hz >= 8000 && hz <= 384000) || !frames || frames > 65536) return;
    if (atomic_exchange_explicit(&m->busy, 1, memory_order_acquire)) return;
    mic_sync(m);
    unsigned rate = atomic_load(&m->rate);
    if (rate && atomic_load(&m->token) == token) {
        const double step = hz / rate;
        for (unsigned i = 0; i < frames; ++i) {
            float sample = pcm[i];
            if (!(sample >= -1 && sample <= 1)) sample = sample > 0 ? 1 : (sample < 0 ? -1 : 0);
            if (!m->primed) {
                m->prev = sample;
                m->primed = 1;
            }
            /* phase zero at the first sample. A full ring sheds the oldest
               samples rather than replaying an old sentence on a stalled VM. */
            while (m->phase <= 0.0) {
                float f = sample + (float)m->phase * (sample - m->prev);
                if (m->tail - m->head == HV_MIC_FRAMES) m->head++;
                m->samples[m->tail++ % HV_MIC_FRAMES] = f;
                m->phase += step;
            }
            m->prev = sample;
            m->phase -= 1.0;
        }
    }
    atomic_store_explicit(&m->busy, 0, memory_order_release);
}

static uint32_t mic_copy(HvVirtioSnd *d, const HvVirtqElem *e, uint32_t bytes, int silence) {
    HvMicBuffer *m = &d->mic;
    HvSndInput *in = &d->input;
    uint32_t off = 0;
    while (off < bytes) {
        union { int16_t s16[512]; int32_t s32[512]; float f32[512]; } out;
        memset(&out, 0, sizeof out);
        unsigned frames = (bytes - off) / in->frame_bytes;
        if (frames > 256) frames = 256;
        if (!silence && !atomic_exchange_explicit(&m->busy, 1, memory_order_acquire)) {
            mic_sync(m);
            if (atomic_load(&m->token)) {
                for (unsigned i = 0; i < frames && m->head != m->tail; i++) {
                    float x = m->samples[m->head++ % HV_MIC_FRAMES];
                    for (unsigned ch = 0; ch < in->channels; ch++) {
                        unsigned ix = i * in->channels + ch;
                        if (in->format == HV_VSND_FMT_S16) out.s16[ix] = (int16_t)(x * 32767.0f);
                        else if (in->format == HV_VSND_FMT_S32) out.s32[ix] = (int32_t)((double)x * 2147483647.0);
                        else out.f32[ix] = x;
                    }
                }
            }
            atomic_store_explicit(&m->busy, 0, memory_order_release);
        }
        unsigned n = frames * in->frame_bytes;
        if (!n || hv_virtq_write(&d->vio, e, off, &out, n) != n) break;
        off += n;
    }
    return off;
}

static void mic_poll(HvVirtioSnd *d, int release) {
    HvVirtio *v = &d->vio;
    HvSndInput *in = &d->input;
    if (!(v->status & 4) || !v->q[RXQ].enabled || (!release && !in->running)) return;
    int any = 0;
    uint64_t now = now_ns();
    for (unsigned k = 0; k < v->q[RXQ].size; k++) {
        HvVirtqElem *e = &in->elem;
        if (!in->held) {
            if (hv_virtq_pop(v, RXQ, e) <= 0) break;
            in->held = 1;
            in->due = 0;
        }
        uint64_t capacity = 0;
        for (int i = 0; i < e->nseg; ++i)
            if (e->seg[i].write) capacity += e->seg[i].len;
        uint32_t id, cap = capacity > UINT32_MAX ? 0 : (uint32_t)capacity;
        uint32_t bytes = cap >= 8 ? cap - 8 : 0;
        int valid = hv_virtq_read(v, e, 0, &id, sizeof id) == 4 && id == 1 &&
                    in->frame_bytes && in->rate_hz && bytes && bytes <= HV_VSND_RING &&
                    bytes % in->frame_bytes == 0;
        if (valid && !release) {
            if (!in->due) {
                uint64_t duration = (uint64_t)(bytes / in->frame_bytes) * 1000000000ull / in->rate_hz;
                if (now > in->last + 50000000ull) in->last = now;
                in->due = in->last + duration;
            }
            if (now < in->due) break;
            in->last = in->due;
        }
        uint8_t st[8] = {0};
        uint32_t n = valid ? mic_copy(d, e, bytes, release) : 0;
        put32(st, valid && n == bytes ? S_OK : S_BAD_MSG);
        uint32_t status_len = cap >= 8 ? hv_virtq_write(v, e, bytes, st, 8) : 0;
        hv_virtq_push(v, RXQ, e, n + status_len);
        in->held = 0;
        any = 1;
    }
    if (any) hv_virtio_interrupt(v);
}

static uint32_t mic_control(HvVirtioSnd *d, uint32_t code, const uint8_t *req, uint32_t got) {
    HvSndInput *in = &d->input;
    if (logging()) fprintf(stderr, "virtio-snd: input control %#x, %u channels at %u Hz\n",
                           code, in->channels, in->rate_hz);
    switch (code) {
    case R_PCM_SET_PARAMS: {
        unsigned ch = req[20], fmt = req[21], rate = req[22];
        if (got < 24 || in->running || !ch || ch > 2 ||
            (fmt != HV_VSND_FMT_S16 && fmt != HV_VSND_FMT_S32 && fmt != HV_VSND_FMT_FLOAT) ||
            (rate != HV_VSND_RATE_44100 && rate != HV_VSND_RATE_48000)) return S_NOT_SUPP;
        in->channels = ch;
        in->format = fmt;
        in->rate_hz = rate == HV_VSND_RATE_44100 ? 44100 : 48000;
        in->frame_bytes = ch * format_bytes(fmt);
        in->prepared = 0;
        break;
    }
    case R_PCM_PREPARE:
        if (!in->frame_bytes || in->running) return S_BAD_MSG;
        in->prepared = 1;
        break;
    case R_PCM_START:
        if (!in->prepared) return S_BAD_MSG;
        if (!in->running) {
            in->last = now_ns();
            in->due = 0;
            in->running = 1;
            mic_rate(d, in->rate_hz);
        }
        break;
    case R_PCM_STOP:
    case R_PCM_RELEASE:
        in->running = 0;
        mic_rate(d, 0);
        if (code == R_PCM_RELEASE) {
            mic_poll(d, 1);
            in->prepared = 0;
        }
        break;
    default:
        return S_NOT_SUPP;
    }
    return S_OK;
}

static void mic_reset(HvVirtio *v) {
    HvVirtioSnd *d = v->dev;
    mic_rate(d, 0);
    memset(&d->input, 0, sizeof d->input);
}

void hv_virtio_snd_enable_input(HvVirtioSnd *d) {
    /* Two jacks, two streams, and a channel map for each direction. */
    for (int i = 0; i < 3; ++i) put32(d->vio.config + i * 4, 2);
    d->vio.on_reset = mic_reset;
}

/* ---- control queue ---- */

static uint32_t control(HvVirtioSnd *d, const HvVirtqElem *e) {
    HvVirtio *v = &d->vio;
    uint8_t req[32] = {0}, resp[4 + 2 * 32];
    uint32_t got = hv_virtq_read(v, e, 0, req, sizeof req);
    uint32_t code, status = S_OK, rlen = 4;
    memcpy(&code, req, 4);
    memset(resp, 0, sizeof resp);
    uint32_t start, count, size, stream;
    memcpy(&start, req + 4, 4);
    memcpy(&count, req + 8, 4);
    memcpy(&size, req + 12, 4);
    stream = start; /* virtio_snd_pcm_hdr: stream_id at the same place */
    if (got < 4) code = 0;
    unsigned streams = v->config[4] == 2 ? 2 : 1;
    if (streams == 2 && stream == 1 && code >= R_PCM_SET_PARAMS && code <= R_PCM_STOP) {
        put32(resp, mic_control(d, code, req, got));
        return hv_virtq_write(v, e, 0, resp, 4);
    }
    switch (code) {
    case R_PCM_INFO:
    case R_CHMAP_INFO:
    case R_JACK_INFO:
        if (got < 16 || start >= streams || !count || count > streams - start || !size || size > 32) {
            status = S_BAD_MSG;
            break;
        }
        for (uint32_t i = 0; i < count; i++) {
            uint8_t desc[32] = {0};
            unsigned input = start + i;
            if (code == R_PCM_INFO) {
                uint64_t formats = 1ull << HV_VSND_FMT_S16 | 1ull << HV_VSND_FMT_S32 | 1ull << HV_VSND_FMT_FLOAT;
                uint64_t rates = 1ull << HV_VSND_RATE_44100 | 1ull << HV_VSND_RATE_48000;
                memcpy(desc + 8, &formats, 8);
                memcpy(desc + 16, &rates, 8);
                desc[24] = input;
                desc[25] = 1;
                desc[26] = 2;
            } else if (code == R_CHMAP_INFO) {
                desc[4] = input;
                desc[5] = 2;
                desc[6] = CHMAP_FL;
                desc[7] = CHMAP_FR;
            } else {
                put32(desc + 8, input ? 0x90a60120 : 0x01014010);
                put32(desc + 12, input ? 0x20 : 0x10);
                desc[16] = 1;
            }
            memcpy(resp + 4 + i * size, desc, size);
        }
        rlen = 4 + count * size;
        break;
    case R_JACK_REMAP:
        break;
    case R_PCM_SET_PARAMS: {
        uint32_t buffer_bytes, period_bytes;
        memcpy(&buffer_bytes, req + 8, 4);
        memcpy(&period_bytes, req + 12, 4);
        unsigned ch = req[20], fmt = req[21], rate = req[22];
        if (stream != 0 || ch < 1 || ch > 2 || (fmt != HV_VSND_FMT_S16 && fmt != HV_VSND_FMT_S32 && fmt != HV_VSND_FMT_FLOAT) ||
            (rate != HV_VSND_RATE_44100 && rate != HV_VSND_RATE_48000) || d->running) {
            status = S_NOT_SUPP;
            break;
        }
        d->channels = ch;
        d->format = fmt;
        d->rate = rate;
        d->rate_hz = rate == HV_VSND_RATE_44100 ? 44100 : 48000;
        d->frame_bytes = ch * format_bytes(fmt);
        d->buffer_bytes = buffer_bytes;
        d->period_bytes = period_bytes;
        break;
    }
    case R_PCM_PREPARE:
        if (stream != 0 || !d->frame_bytes) status = S_BAD_MSG;
        else d->prepared = 1;
        break;
    case R_PCM_START:
        if (stream != 0 || !d->prepared) {
            status = S_BAD_MSG;
            break;
        }
        if (!d->running) {
            d->running = 1;
            d->clock_start_ns = now_ns();
            d->clock_start_consumed = atomic_load(&d->consumed);
            int (*start_fn)(void *, unsigned, unsigned, unsigned) = __atomic_load_n(&d->backend.start, __ATOMIC_ACQUIRE);
            if (start_fn && start_fn(d->backend.opaque, d->channels, d->format, d->rate_hz) != 0)
                __atomic_store_n(&d->backend.start, NULL, __ATOMIC_RELEASE); /* the host cannot play it: drain by the clock instead */
        }
        break;
    case R_PCM_STOP:
        if (stream != 0) {
            status = S_BAD_MSG;
            break;
        }
        if (d->running && d->backend.stop) d->backend.stop(d->backend.opaque);
        d->running = 0;
        break;
    case R_PCM_RELEASE:
        if (stream != 0) {
            status = S_BAD_MSG;
            break;
        }
        if (d->running && d->backend.stop) d->backend.stop(d->backend.opaque);
        d->running = 0;
        d->prepared = 0;
        /* Every buffer still held goes back now (the spec requires it). */
        for (; d->pcopy != d->ptail; d->pcopy++) d->pending_end[d->pcopy % HV_VSND_PENDING] = atomic_load(&d->written);
        atomic_store(&d->consumed, atomic_load(&d->written));
        break;
    default:
        status = S_NOT_SUPP;
        break;
    }
    if (logging())
        fprintf(stderr, "virtio-snd: request %#x [%u %u %u] -> %#x (ch %u fmt %u rate %u buffer %u period %u)\n", code, start, count, size, status,
                d->channels, d->format, d->rate_hz, d->buffer_bytes, d->period_bytes);
    put32(resp, status);
    return hv_virtq_write(v, e, 0, resp, rlen);
}

/* ---- transmit ---- */

/* Copy waiting buffers' audio into the ring while there is room. Their data is
   still in guest memory, so copying can wait. Return how many bytes must have
   been consumed to fit the next buffer, or UINT64_MAX when all are copied. */

static uint64_t fill_ring(HvVirtioSnd *d) {
    HvVirtio *v = &d->vio;
    while (d->pcopy != d->ptail) {
        HvVirtqElem *e = &d->pending[d->pcopy % HV_VSND_PENDING];
        uint32_t len = readable(e);
        len = len > 4 ? len - 4 : 0;
        uint64_t w = atomic_load(&d->written);
        if (len > HV_VSND_RING) len = HV_VSND_RING;
        if (w + len - atomic_load(&d->consumed) > HV_VSND_RING) return w + len - HV_VSND_RING;
        uint32_t off = 0;
        while (off < len) {
            uint32_t at = (uint32_t)((w + off) % HV_VSND_RING), n = len - off;
            if (n > HV_VSND_RING - at) n = HV_VSND_RING - at;
            hv_virtq_read(v, e, 4 + off, d->ring + at, n);
            off += n;
        }
        atomic_store_explicit(&d->written, w + len, memory_order_release);
        d->pending_end[d->pcopy % HV_VSND_PENDING] = w + len;
        d->pcopy++;
        d->xfers++;
    }
    return UINT64_MAX;
}

static uint64_t take_tx(HvVirtioSnd *d) {
    HvVirtio *v = &d->vio;
    if (!(v->status & 4) || !v->q[TXQ].enabled) return UINT64_MAX;
    while (d->ptail - d->phead < HV_VSND_PENDING) {
        if (hv_virtq_pop(v, TXQ, &d->pending[d->ptail % HV_VSND_PENDING]) <= 0) break;
        d->ptail++;
    }
    return fill_ring(d);
}

static void arm_wake(HvVirtioSnd *d, uint64_t next, uint64_t consumed) {
    if (d->phead != d->pcopy && d->pending_end[d->phead % HV_VSND_PENDING] < next)
        next = d->pending_end[d->phead % HV_VSND_PENDING];
    if (atomic_load_explicit(&d->wake_at, memory_order_relaxed) != next) {
        /* A render may cross the new position while we're publishing it. Either
           the render sees it or this check sees the render's consumption. */
        atomic_store(&d->wake_at, next);
        consumed = atomic_load(&d->consumed);
    }
    if (consumed >= next) hv_machine_wake(d->vio.m);
}

void hv_virtio_snd_poll(HvVirtioSnd *d) {
    if (!d) return;
    HvVirtio *v = &d->vio;
    if (d->input.running) mic_poll(d, 0);
    /* No backend: the stream plays at its rate by the wall clock. */
    if (d->running && !__atomic_load_n(&d->backend.start, __ATOMIC_ACQUIRE) && d->frame_bytes) {
        uint64_t now = now_ns();
        uint64_t target = d->clock_start_consumed +
                          (now - d->clock_start_ns) * d->rate_hz / 1000000000ull * d->frame_bytes;
        uint64_t w = atomic_load(&d->written);
        if (target > w) { /* ran dry: restart the clock from here */
            target = w;
            d->clock_start_ns = now;
            d->clock_start_consumed = w;
        }
        /* Only ever forward: a host render that was still finishing may have moved it on. */
        uint64_t c = atomic_load(&d->consumed);
        while (target > c && !atomic_compare_exchange_weak(&d->consumed, &c, target)) {}
    }
    uint64_t refill_at = take_tx(d);
    uint64_t c = atomic_load_explicit(&d->consumed, memory_order_acquire);
    int any = 0;
    while (d->phead != d->pcopy && d->pending_end[d->phead % HV_VSND_PENDING] <= c) {
        HvVirtqElem *e = &d->pending[d->phead % HV_VSND_PENDING];
        uint8_t st[8] = {0};
        put32(st, S_OK);
        uint64_t queued = atomic_load(&d->written) - c;
        /* ALSA already counts pending periods in its hardware pointer.
           Each completed period here has actually played. Reporting
           later periods as delay too makes the player wait twice. */
        put32(st + 4, d->alsa_delay ? 0 : (uint32_t)queued);
        hv_virtq_write(v, e, 0, st, 8);
        hv_virtq_push(v, TXQ, e, 8);
        d->phead++;
        any = 1;
    }
    if (any) {
        hv_virtio_interrupt(v);
        refill_at = take_tx(d); /* room for more */
    }
    arm_wake(d, refill_at, c);
}

uint32_t hv_virtio_snd_pull(HvVirtioSnd *d, void *buf, uint32_t len) {
    uint64_t c = atomic_load_explicit(&d->consumed, memory_order_relaxed);
    uint64_t w = atomic_load_explicit(&d->written, memory_order_acquire);
    uint32_t n = w - c < len ? (uint32_t)(w - c) : len;
    uint32_t off = 0;
    while (off < n) {
        uint32_t at = (uint32_t)((c + off) % HV_VSND_RING), k = n - off;
        if (k > HV_VSND_RING - at) k = HV_VSND_RING - at;
        memcpy((uint8_t *)buf + off, d->ring + at, k);
        off += k;
    }
    if (n < len) {
        memset((uint8_t *)buf + n, 0, len - n);
        if (d->running) d->underruns++;
    }
    /* compare-exchange: a release on the CPU thread may have moved it on */
    if (n && atomic_compare_exchange_strong(&d->consumed, &c, c + n) && c + n >= atomic_load(&d->wake_at))
        hv_machine_wake(d->vio.m);
    return n;
}

static void notify(HvVirtio *v, int q) {
    HvVirtioSnd *d = v->dev;
    static HvVirtqElem e;
    if (q == CTLQ) {
        int any = 0;
        while (hv_virtq_pop(v, q, &e) > 0) {
            hv_virtq_push(v, q, &e, control(d, &e));
            any = 1;
        }
        if (any) hv_virtio_interrupt(v);
        hv_virtio_snd_poll(d); /* a release may have freed buffers */
    } else if (q == TXQ) {
        uint64_t refill_at = take_tx(d);
        arm_wake(d, refill_at, atomic_load(&d->consumed));
    } else if (q == RXQ && v->config[4] == 2) {
        mic_poll(d, 0);
    } else if (q == RXQ) { /* no input stream */
        int any = 0;
        while (hv_virtq_pop(v, q, &e) > 0) {
            uint8_t st[8] = {0};
            put32(st, S_BAD_MSG);
            hv_virtq_write(v, &e, 0, st, 8);
            hv_virtq_push(v, q, &e, 8);
            any = 1;
        }
        if (any) hv_virtio_interrupt(v);
    } /* event queue: kept for events we never send */
}

HvVirtioSnd *hv_virtio_snd_create(HvMachine *m, HvPcie *bus) {
    HvVirtioSnd *d = calloc(1, sizeof *d);
    HvVirtio *v = &d->vio;
    hv_virtio_init(v, m, 25, 0x040100, 4, 0); /* sound device, multimedia audio */
    v->dev = d;
    v->notify = notify;
    uint32_t jacks = 1, streams = 1, chmaps = 1;
    memcpy(v->config, &jacks, 4);
    memcpy(v->config + 4, &streams, 4);
    memcpy(v->config + 8, &chmaps, 4);
    v->config_len = 12;
    d->ring = calloc(1, HV_VSND_RING);
    atomic_init(&d->mic.rate, 0);
    atomic_init(&d->mic.busy, 0);
    atomic_init(&d->mic.token, 0);
    atomic_init(&d->mic.epoch, 0);
    atomic_init(&d->wake_at, UINT64_MAX);
    hv_pcie_attach(bus, &v->pci);
    return d;
}

/* After a pause or a restore: the host's player again for a stream that was playing, and the clock that drains it
   without one starts from now (host times from before mean nothing). */
void hv_virtio_snd_resume(HvVirtioSnd *d) {
    if (!d) return;
    d->input.last = now_ns();
    d->input.due = 0;
    mic_rate(d, d->input.running ? d->input.rate_hz : 0);
    atomic_store(&d->wake_at, 0); /* the first pull can wake the CPU before its first poll */
    d->clock_start_ns = now_ns();
    d->clock_start_consumed = atomic_load(&d->consumed);
    int (*start_fn)(void *, unsigned, unsigned, unsigned) = __atomic_load_n(&d->backend.start, __ATOMIC_ACQUIRE);
    if (d->running && start_fn && start_fn(d->backend.opaque, d->channels, d->format, d->rate_hz) != 0)
        __atomic_store_n(&d->backend.start, NULL, __ATOMIC_RELEASE);
}
