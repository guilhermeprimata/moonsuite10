#include "ms/ms_mixlog.h"
#include "ms_hal.h"
#include "mtn/storage.h" /* reuse mtn_crc32 cleanly (zero extra CRC code!) */
#include <string.h>

static uint32_t sector_addr(uint8_t sec)
{
    return MS_MIXLOG_FL_BASE + (uint32_t)(sec % MS_MIXLOG_SECTORS) * MS_MIXLOG_SECTOR_SZ;
}

static uint32_t page_crc(const ms_mixlog_page_t *p)
{
    uint16_t cnt = (p->count <= MS_MIXLOG_EVT_PER_SEC) ? p->count : MS_MIXLOG_EVT_PER_SEC;
    uint32_t c = mtn_crc32(&p->magic, 12u);
    if (cnt > 0u) {
        c ^= mtn_crc32(p->evts, (size_t)cnt * sizeof(ms_mixlog_evt_t));
    }
    return c;
}

static bool read_sector_header(uint8_t sec, uint32_t *out_seq, uint16_t *out_cnt, uint32_t *out_crc)
{
    uint32_t hdr[4];
    if (!ms_hal_flash_read(sector_addr(sec), hdr, sizeof(hdr))) return false;
    if (hdr[0] != MS_MIXLOG_PAGE_MAGIC) return false;
    uint16_t cnt = (uint16_t)(hdr[2] & 0xFFFFu);
    if (cnt == 0u || cnt > MS_MIXLOG_EVT_PER_SEC) return false;
    if (out_seq) *out_seq = hdr[1];
    if (out_cnt) *out_cnt = cnt;
    if (out_crc) *out_crc = hdr[3];
    return true;
}

static bool load_valid_sector(uint8_t sec, ms_mixlog_page_t *out_page)
{
    if (!ms_hal_flash_read(sector_addr(sec), out_page, sizeof(*out_page))) return false;
    if (out_page->magic != MS_MIXLOG_PAGE_MAGIC) return false;
    if (out_page->count == 0u || out_page->count > MS_MIXLOG_EVT_PER_SEC) return false;
    if (out_page->crc32 != page_crc(out_page)) return false;
    return true;
}

void ms_mixlog_init(ms_mixlog_t *log)
{
    if (!log) return;
    memset(log, 0, sizeof(*log));
    uint32_t best_seq = 0u;
    uint8_t  best_sec = 0u;
    bool     found = false;
    for (uint8_t s = 0u; s < MS_MIXLOG_SECTORS; ++s) {
        uint32_t seq = 0u;
        uint16_t cnt = 0u;
        if (read_sector_header(s, &seq, &cnt, NULL)) {
            if (!found || seq > best_seq) {
                best_seq = seq;
                best_sec = s;
                found = true;
            }
        }
    }
    if (found) {
        log->next_seq = best_seq + 1u;
        log->write_sector = (uint8_t)((best_sec + 1u) % MS_MIXLOG_SECTORS);
    } else {
        log->next_seq = 1u;
        log->write_sector = 0u;
    }
    log->ram_page.magic = MS_MIXLOG_PAGE_MAGIC;
    log->ram_page.seq = log->next_seq;
}

void ms_mixlog_push(ms_mixlog_t *log, uint8_t slot, uint16_t bar, uint8_t step,
                    ms_log_type_t type, uint8_t a, uint8_t b, uint8_t c, uint8_t flags)
{
    if (!log || type == MS_LOG_NONE) return;
    if (log->ram_page.count >= MS_MIXLOG_EVT_PER_SEC) {
        (void)ms_mixlog_flush(log);
    }
    if (log->ram_page.count >= MS_MIXLOG_EVT_PER_SEC) {
        /* Flash unavailable fallback: overwrite oldest in RAM cleanly */
        log->ram_page.count = 0u;
    }
    ms_mixlog_evt_t *e = &log->ram_page.evts[log->ram_page.count++];
    e->bar       = bar;
    e->slot_step = (uint8_t)(((slot & 0x0Fu) << 4) | (step & 0x0Fu));
    e->type      = (uint8_t)type;
    e->a         = a;
    e->b         = b;
    e->c         = c;
    e->flags     = flags;
    log->dirty   = true;
    log->last_evt_ms = ms_hal_time_us() / 1000u;
}

bool ms_mixlog_flush(ms_mixlog_t *log)
{
    if (!log || !log->dirty || log->ram_page.count == 0u) return true;
    log->ram_page.magic    = MS_MIXLOG_PAGE_MAGIC;
    log->ram_page.seq      = log->next_seq;
    log->ram_page.reserved = 0u;
    log->ram_page.crc32    = page_crc(&log->ram_page);

    uint32_t addr = sector_addr(log->write_sector);
    if (!ms_hal_flash_erase4k(addr)) return false;
    size_t wlen = 16u + (size_t)log->ram_page.count * sizeof(ms_mixlog_evt_t);
    if (!ms_hal_flash_write(addr, &log->ram_page, wlen)) return false;

    log->next_seq++;
    log->write_sector = (uint8_t)((log->write_sector + 1u) % MS_MIXLOG_SECTORS);
    log->ram_page.count = 0u;
    log->ram_page.seq = log->next_seq;
    log->dirty = false;
    return true;
}

bool ms_mixlog_clear(ms_mixlog_t *log)
{
    if (!log) return false;
    bool ok = true;
    for (uint8_t s = 0u; s < MS_MIXLOG_SECTORS; ++s) {
        if (!ms_hal_flash_erase4k(sector_addr(s))) ok = false;
    }
    log->ram_page.count = 0u;
    log->next_seq = 1u;
    log->write_sector = 0u;
    log->ram_page.seq = 1u;
    log->dirty = false;
    log->tx_active = false;
    return ok;
}

uint16_t ms_mixlog_total_events(const ms_mixlog_t *log)
{
    if (!log) return 0u;
    uint32_t tot = log->ram_page.count;
    for (uint8_t s = 0u; s < MS_MIXLOG_SECTORS; ++s) {
        uint16_t cnt = 0u;
        if (read_sector_header(s, NULL, &cnt, NULL)) tot += cnt;
    }
    return (tot > 65535u) ? 65535u : (uint16_t)tot;
}

/* Pack raw bytes into MIDI-safe 7-bit groups (1 MSB byte + up to 7 data bytes) */
static size_t pack_7bit(const uint8_t *src, size_t n, uint8_t *dst)
{
    size_t out = 0u;
    for (size_t i = 0u; i < n; i += 7u) {
        size_t chunk = (n - i >= 7u) ? 7u : (n - i);
        uint8_t msb = 0u;
        for (size_t j = 0u; j < chunk; ++j) {
            if (src[i + j] & 0x80u) msb |= (uint8_t)(1u << j);
        }
        dst[out++] = msb;
        for (size_t j = 0u; j < chunk; ++j) {
            dst[out++] = (uint8_t)(src[i + j] & 0x7Fu);
        }
    }
    return out;
}

static bool send_header_packet(const ms_mixlog_t *log, uint16_t total_evts)
{
    ms_hal_perf_t perf;
    ms_hal_get_perf(&perf);
    uint32_t drops = perf.midi_tx_drops + perf.midi_rx_drops;
    if (drops > 127u) drops = 127u;
    uint32_t xruns = (perf.audio_xruns > 127u) ? 127u : perf.audio_xruns;
    uint8_t pkt[16];
    pkt[0]  = 0xF0u;
    pkt[1]  = 0x7Du; /* Educational / Private SysEx */
    pkt[2]  = 'M';
    pkt[3]  = 'L';
    pkt[4]  = 'H';   /* Moon Log Header / Ping response */
    pkt[5]  = 1u;    /* Protocol v1 */
    pkt[6]  = (uint8_t)((total_evts >> 7) & 0x7Fu);
    pkt[7]  = (uint8_t)(total_evts & 0x7Fu);
    pkt[8]  = (uint8_t)(perf.sram_used_kb & 0x7Fu);
    pkt[9]  = (uint8_t)((perf.sram_used_kb >> 7) & 0x7Fu);
    pkt[10] = (uint8_t)(perf.cpu_cur_pct & 0x7Fu);
    pkt[11] = (uint8_t)(perf.cpu_peak_pct & 0x7Fu);
    pkt[12] = (uint8_t)(xruns & 0x7Fu);
    pkt[13] = (uint8_t)(drops & 0x7Fu);
    pkt[14] = (uint8_t)(log->write_sector & 0x7Fu);
    pkt[15] = 0xF7u;
    return ms_hal_midi_send(MS_MIDI_USB, pkt, sizeof(pkt));
}

bool ms_mixlog_on_midi_byte(ms_mixlog_t *log, uint8_t byte)
{
    if (!log) return false;
    if (byte == 0xF0u) {
        log->rx_in_syx = true;
        log->rx_len = 0u;
        log->rx_buf[log->rx_len++] = byte;
        return true;
    }
    if (!log->rx_in_syx) return false;

    if (byte == 0xF7u) {
        if (log->rx_len < sizeof(log->rx_buf)) log->rx_buf[log->rx_len++] = byte;
        log->rx_in_syx = false;

        /* Match F0 7D 'M' 'L' <cmd> <arg> F7 */
        if (log->rx_len >= 7u && log->rx_buf[1] == 0x7Du &&
            log->rx_buf[2] == 'M' && log->rx_buf[3] == 'L') {
            uint8_t cmd = log->rx_buf[4];
            if (cmd == 'R') { /* Read / Dump full log */
                log->tx_total_evts = ms_mixlog_total_events(log);
                log->tx_sent_evts  = 0u;
                log->tx_pkt_seq    = 0u;
                log->tx_sec_idx    = 0u;
                log->tx_evt_idx    = 0u;
                log->tx_stage      = 0u;
                log->tx_active     = true;
            } else if (cmd == 'C') { /* Clear log */
                bool ok = ms_mixlog_clear(log);
                uint8_t ack[7] = { 0xF0u, 0x7Du, 'M', 'L', 'K', ok ? 1u : 0u, 0xF7u };
                (void)ms_hal_midi_send(MS_MIDI_USB, ack, sizeof(ack));
            } else if (cmd == 'P') { /* Live telemetry Ping */
                (void)send_header_packet(log, ms_mixlog_total_events(log));
            }
        }
        return true;
    }

    if (byte & 0x80u) {
        /* Real-time MIDI clock/start/stop may interleave SysEx; ignore without aborting */
        return false;
    }
    if (log->rx_len < sizeof(log->rx_buf)) {
        log->rx_buf[log->rx_len++] = byte;
    }
    return true;
}

static bool send_events_chunk(ms_mixlog_t *log, const ms_mixlog_evt_t *evts, uint16_t count)
{
    /* Up to 4 events = 32 raw bytes -> 37 packed 7-bit bytes -> 44-byte SysEx frame! */
    uint8_t pkt[48];
    pkt[0] = 0xF0u;
    pkt[1] = 0x7Du;
    pkt[2] = 'M';
    pkt[3] = 'L';
    pkt[4] = 'D';
    pkt[5] = (uint8_t)(log->tx_pkt_seq & 0x7Fu);
    pkt[6] = (uint8_t)(count & 0x7Fu);
    size_t plen = pack_7bit((const uint8_t *)evts, (size_t)count * sizeof(ms_mixlog_evt_t), &pkt[7]);
    pkt[7u + plen] = 0xF7u;
    if (!ms_hal_midi_send(MS_MIDI_USB, pkt, 8u + plen)) return false;
    log->tx_pkt_seq++;
    log->tx_sent_evts = (uint16_t)(log->tx_sent_evts + count);
    return true;
}

void ms_mixlog_service_tx(ms_mixlog_t *log)
{
    if (!log || !log->tx_active) return;

    if (log->tx_stage == 0u) {
        if (send_header_packet(log, log->tx_total_evts)) {
            log->tx_stage = 1u;
            log->tx_sec_idx = 0u;
            log->tx_evt_idx = 0u;
        }
        return;
    }

    if (log->tx_stage == 1u) {
        /* Walk oldest-to-newest Flash sectors: start at write_sector and wrap */
        while (log->tx_sec_idx < MS_MIXLOG_SECTORS) {
            uint8_t phys = (uint8_t)((log->write_sector + log->tx_sec_idx) % MS_MIXLOG_SECTORS);
            if (log->tx_evt_idx == 0u) {
                if (!load_valid_sector(phys, &log->tx_read_page)) {
                    log->tx_sec_idx++;
                    continue;
                }
            }
            if (log->tx_evt_idx < log->tx_read_page.count) {
                uint16_t rem = (uint16_t)(log->tx_read_page.count - log->tx_evt_idx);
                uint16_t n = (rem > 4u) ? 4u : rem;
                if (send_events_chunk(log, &log->tx_read_page.evts[log->tx_evt_idx], n)) {
                    log->tx_evt_idx = (uint16_t)(log->tx_evt_idx + n);
                }
                return; /* 1 packet per tick keeps USB FIFO 100% drop-free! */
            }
            log->tx_evt_idx = 0u;
            log->tx_sec_idx++;
        }
        log->tx_stage = 2u;
        log->tx_evt_idx = 0u;
        return;
    }

    if (log->tx_stage == 2u) {
        if (log->tx_evt_idx < log->ram_page.count) {
            uint16_t rem = (uint16_t)(log->ram_page.count - log->tx_evt_idx);
            uint16_t n = (rem > 4u) ? 4u : rem;
            if (send_events_chunk(log, &log->ram_page.evts[log->tx_evt_idx], n)) {
                log->tx_evt_idx = (uint16_t)(log->tx_evt_idx + n);
            }
            return;
        }
        log->tx_stage = 3u;
        return;
    }

    /* Stage 3: End-of-dump marker */
    uint8_t end_pkt[8] = {
        0xF0u, 0x7Du, 'M', 'L', 'E',
        (uint8_t)((log->tx_sent_evts >> 7) & 0x7Fu),
        (uint8_t)(log->tx_sent_evts & 0x7Fu),
        0xF7u
    };
    if (ms_hal_midi_send(MS_MIDI_USB, end_pkt, sizeof(end_pkt))) {
        log->tx_active = false;
    }
}
