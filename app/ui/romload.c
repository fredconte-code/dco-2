/* Copyright (c) 2026 Conte Audio Lab */
/* The player's OS ROM in the flash: the loader's frames, the region's checks, and the engine's tables read from the
 * image (aj_rom_from_image). See romload.h. */
#include "romload.h"

#include "aj_libc.h"

static const uint8_t MAGIC[8] = {'D', 'C', 'O', '2', 'R', 'O', 'M', '1'};

uint32_t rl_crc32(uint32_t crc, const uint8_t *p, uint32_t n)
{
    uint32_t i;
    int k;
    crc = ~crc;
    for (i = 0; i < n; i++) {
        crc ^= p[i];
        for (k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

static uint32_t be16(const uint8_t *os, uint32_t at) { return (uint32_t)os[at] << 8 | os[at + 1]; }

/* the DCO words ($31F8) rising semitone by semitone, each next to its slope ($32DB), and the time table ($3519)
 * from fast to slow: the JU-2's (2.4 and 2.5 hold the same tables; the JU-1's and the MKS-50's are elsewhere) */
int rl_os_ok(const uint8_t *os)
{
    uint32_t i;
    for (i = 0; i + 1 < 107; i++) {
        uint32_t w = be16(os, 0x31F8 + 2 * i), next = be16(os, 0x31F8 + 2 * i + 2);
        if (next <= w || be16(os, 0x32DB + 2 * i) != next - w)
            return 0;
    }
    return be16(os, 0x3519) < be16(os, 0x3519 + 2 * 127);
}

static uint32_t le32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

int rl_rom(const rl_flash_t *fl, aj_rom_t *rom)
{
    const uint8_t *head = fl->read(0), *os = fl->read(RL_HEAD);
    if (!head || !os || memcmp(head, MAGIC, 8) != 0 || le32(head + 8) != RL_PAYLOAD)
        return 0;
    if (rl_crc32(0, os, RL_PAYLOAD) != le32(head + 12) || !rl_os_ok(os))
        return 0;
    return aj_rom_from_image(rom, os, RL_PAYLOAD) == 0;
}

void rl_init(rl_t *r, const rl_flash_t *fl)
{
    memset(r, 0, sizeof *r);
    r->fl = fl;
}

static uint32_t num7(const uint8_t *p, int n)     /* n bytes of 7 bits, low first */
{
    uint32_t v = 0;
    int i;
    for (i = n - 1; i >= 0; i--)
        v = v << 7 | (p[i] & 0x7Fu);
    return v;
}

static int reply(uint8_t *out, int code, uint32_t arg)
{
    int i;
    out[0] = 0x7D;
    out[1] = 0x44;
    out[2] = 0x43;
    out[3] = 0x7F;
    out[4] = (uint8_t)code;
    for (i = 0; i < 4; i++)
        out[5 + i] = (uint8_t)(arg >> (7 * i) & 0x7Fu);
    return RL_REPLY;
}

/* 7 bytes packed in 8: the first holds their top bits (bit i: byte i's), then their low 7 bits */
static uint32_t unpack(const uint8_t *src, uint32_t n_src, uint8_t *dst, uint32_t max)
{
    uint32_t got = 0, i;
    while (n_src > 0) {
        uint32_t k = n_src - 1 < 7u ? n_src - 1 : 7u;
        for (i = 0; i < k && got < max; i++)
            dst[got++] = (uint8_t)((src[1 + i] & 0x7Fu) | ((src[0] >> i & 1u) << 7));
        src += k + 1;
        n_src -= k + 1;
    }
    return got;
}

/* erase ahead of the bytes about to be written: the region below r->erased is erased */
static int erase_to(rl_t *r, uint32_t end)
{
    while (r->erased < end) {
        if (r->fl->erase(r->erased))
            return -1;
        r->erased += RL_SECTOR;
    }
    return 0;
}

static int data(rl_t *r, const uint8_t *p, uint32_t n)
{
    uint8_t buf[RL_CHUNK];
    uint32_t off, len;
    if (n < 6)
        return RL_BAD_FRAME;
    off = num7(p, 4);
    len = num7(p + 4, 2);
    if (len == 0 || len > RL_CHUNK || unpack(p + 6, n - 6, buf, len) != len)
        return RL_BAD_FRAME;
    if (off != r->next || off + len > r->size)
        return RL_OUT_OF_ORDER;
    if (erase_to(r, RL_HEAD + off + len) || r->fl->write(RL_HEAD + off, buf, len))
        return RL_FLASH;
    r->next += len;
    return RL_OK;
}

static int finish(rl_t *r, uint32_t crc)
{
    uint8_t head[16];
    const uint8_t *pay = r->fl->read(RL_HEAD);
    if (r->next != r->size)
        return RL_OUT_OF_ORDER;
    if (!pay || rl_crc32(0, pay, r->size) != crc)
        return RL_CRC;
    if (!rl_os_ok(pay))
        return RL_NOT_JU2;
    memcpy(head, MAGIC, 8);
    head[8] = (uint8_t)r->size, head[9] = (uint8_t)(r->size >> 8), head[10] = (uint8_t)(r->size >> 16), head[11] = 0;
    head[12] = (uint8_t)crc, head[13] = (uint8_t)(crc >> 8), head[14] = (uint8_t)(crc >> 16);
    head[15] = (uint8_t)(crc >> 24);
    if (r->fl->write(0, head, sizeof head))
        return RL_FLASH;
    return RL_OK;
}

int rl_sysex(rl_t *r, const uint8_t *p, uint32_t n, uint8_t *out, int *ev)
{
    int code;
    *ev = RL_EV_NONE;
    if (n < 4 || p[0] != 0x7D || p[1] != 0x44 || p[2] != 0x43)
        return -1;
    switch (p[3]) {
    case 0x01:                                     /* begin: the flash erased as the data comes, the head first */
        if (n != 8)
            return reply(out, RL_BAD_FRAME, 0);
        if (num7(p + 4, 4) != RL_PAYLOAD)
            return reply(out, RL_SIZE_WRONG, RL_PAYLOAD);
        r->receiving = 1;
        r->size = RL_PAYLOAD;
        r->next = r->erased = 0;
        *ev = RL_EV_STOP;
        return reply(out, RL_OK, 0);
    case 0x02:
        if (!r->receiving)
            return reply(out, RL_IDLE_NOW, 0);
        code = data(r, p + 4, n - 4);
        if (code != RL_OK && code != RL_OUT_OF_ORDER)
            r->receiving = 0;
        return reply(out, code, r->next);
    case 0x03:
        if (!r->receiving || n != 9)
            return reply(out, r->receiving ? RL_BAD_FRAME : RL_IDLE_NOW, 0);
        r->receiving = 0;
        code = finish(r, num7(p + 4, 5));
        if (code == RL_OK)
            *ev = RL_EV_LOADED;
        return reply(out, code, r->size);
    case 0x04: {                                   /* status: 1 with a ROM in the flash */
        static aj_rom_t tmp;
        return reply(out, RL_OK, (uint32_t)rl_rom(r->fl, &tmp));
    }
    case 0x05:                                     /* remove: without its head the rest is no ROM (rl_rom) */
        if (n != 4)
            return reply(out, RL_BAD_FRAME, 0);
        r->receiving = 0;
        if (r->fl->erase(0))
            return reply(out, RL_FLASH, 0);
        *ev = RL_EV_REMOVED;
        return reply(out, RL_OK, 0);
    default:                                       /* 06 on: the instrument's own (aj_app_sysex) */
        return p[3] >= 0x06 ? -1 : reply(out, RL_BAD_FRAME, 0);
    }
}
