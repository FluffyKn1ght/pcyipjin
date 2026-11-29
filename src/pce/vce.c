#include "pce/vce.h"
#include "memory.h"
#include <stdlib.h>
#include <string.h>

#define REG_CR 0b00
#define REG_CTA 0b01
#define REG_CTRW 0b10

#define CRAM_ADDR_MASK 0x1FF

const u16 PIXEL_SIZES[PCE_VCE_OUTFMT_COUNT] = {[PCE_VCE_OUTFMT_RGB888] = 3,
                                               [PCE_VCE_OUTFMT_BGR888] = 3,
                                               [PCE_VCE_OUTFMT_RGBA8888] = 4,
                                               [PCE_VCE_OUTFMT_ABGR8888] = 4,
                                               [PCE_VCE_OUTFMT_RAW_GRB333] = 2};

const u8 PX_CLOCK_MODULOS[4] = {[PCE_VCE_PXCLOCK_5_37] = 4,
                                [PCE_VCE_PXCLOCK_7_16] = 3,
                                [PCE_VCE_PXCLOCK_10_74] = 2,
                                [PCE_VCE_PXCLOCK_10_74_] = 2};

typedef struct {
    u8 r;
    u8 g;
    u8 b;
} _RGB888Color;

static void _set_px_clock(HuC6260* vce, PCE_VCEPixelClock new_clock) {
    vce->px_clock = new_clock;
    vce->_clock_modulo = PX_CLOCK_MODULOS[new_clock];
}

static inline _RGB888Color _grb333_to_rgb(PCE_VCEColor grb) {
    return (_RGB888Color){.r = grb.r << 5, .g = grb.g << 5, .b = grb.b << 5};
}

static void _put_pixel(u8* outbuf, u16 x, u16 y, PCE_VCEColor vce_color, PCE_VCEOutputFormat fmt) {
    u8 px_size = PIXEL_SIZES[fmt];
    u32 offset = (VCE_MAX_PIXELS_PER_SCANLINE * y) + x;
    if ((px_size * VCE_SCANLINE_COUNT * VCE_MAX_PIXELS_PER_SCANLINE) - offset < px_size) {
        return;
    }

    switch (fmt) {
    case PCE_VCE_OUTFMT_RAW_GRB333: {
        outbuf[offset] = vce_color.word & 0xFF;
        outbuf[offset + 1] = (vce_color.word & 0xFF00) >> 8;

        break;
    }
    case PCE_VCE_OUTFMT_RGB888: {
        _RGB888Color rgb = _grb333_to_rgb(vce_color);
        memcpy(outbuf, &rgb, sizeof(rgb));
        break;
    }
    case PCE_VCE_OUTFMT_RGBA8888: {
        _RGB888Color rgb = _grb333_to_rgb(vce_color);
        memcpy(outbuf + offset, &rgb, sizeof(rgb));
        outbuf[offset + 3] = 0xFF;

        break;
    }
    case PCE_VCE_OUTFMT_BGR888: {
        _RGB888Color rgb = _grb333_to_rgb(vce_color);

        u8 x = rgb.b;
        rgb.b = rgb.r;
        rgb.r = x;

        memcpy(outbuf, &rgb, sizeof(rgb));

        break;
    }
    case PCE_VCE_OUTFMT_ABGR8888: {
        _RGB888Color rgb = _grb333_to_rgb(vce_color);

        u8 x = rgb.b;
        rgb.b = rgb.r;
        rgb.r = x;

        memcpy(outbuf + offset, &rgb, sizeof(rgb));
        outbuf[offset + 3] = 0xFF;

        break;
    }
    }
}

HuC6260* pce_vce_create(PCE_VCEOutputFormat output_fmt) {
    HuC6260* vce = malloc(sizeof(HuC6260));

    vce->output_fmt = output_fmt;
    vce->_output_buf =
        malloc(PIXEL_SIZES[vce->output_fmt] * VCE_SCANLINE_COUNT * VCE_MAX_PIXELS_PER_SCANLINE);

    vce->cram = malloc(sizeof(PCE_VCEColor) * 512);

    pce_vce_reset(vce);

    return vce;
}

void pce_vce_reset(HuC6260* vce) {
    _set_px_clock(vce, PCE_VCE_PXCLOCK_5_37);
    vce->_clock_timer = 0;

    vce->grayscale = false;

    vce->cta = 0;
    memset(vce->cram, 0, sizeof(PCE_VCEColor) * 512);

    vce->_last_vsync = false;

    memset(vce->_output_buf, 0,
           PIXEL_SIZES[vce->output_fmt] * VCE_SCANLINE_COUNT * VCE_MAX_PIXELS_PER_SCANLINE);
    vce->_getframe_called = false;
    vce->_beampos_x = 0;
    vce->_beampos_y = 0;
}

void pce_vce_destroy(HuC6260* vce) {
    free(vce->cram);
    free(vce->_output_buf);
    free(vce);
}

void pce_vce_step(HuC6260* vce, u16 cycles, PCE_DisplayChipOut (*dispchip_step_func)(void*),
                  void* dispchip_step_arg) {
    vce->_clock_timer += cycles;

    while (vce->_clock_timer >= vce->_clock_modulo) {
        PCE_DisplayChipOut dispchip_out = dispchip_step_func(dispchip_step_arg);

        if (dispchip_out.hsync) {
            vce->_beampos_x = 0;

            if (!vce->_last_hsync) {
                vce->_beampos_y++;
            }
        }
        vce->_last_hsync = dispchip_out.hsync;

        if (dispchip_out.vsync) {
            vce->_beampos_y = 0;

            if (!vce->_last_vsync) {
                vce->_getframe_called = false;
            }
        }
        vce->_last_vsync = dispchip_out.vsync;

        if (!(!dispchip_out.cram_addr && dispchip_out.spbg)) {
            u8 spbg_mask = dispchip_out.spbg ? 1 : 0;
            u16 cram_addr = dispchip_out.cram_addr | (spbg_mask << 8);
            PCE_VCEColor vce_color = vce->cram[cram_addr];
            _put_pixel(vce->_output_buf, vce->_beampos_x++, vce->_beampos_y, vce_color,
                       vce->output_fmt);
        }

        vce->_clock_timer -= vce->_clock_modulo;
    }
}

u8 pce_vce_read(HuC6260* vce, u32 addr) {
    u8 vce_addr = addr & 0b110;
    u8 a0 = addr & 0b1;

    if (vce_addr == REG_CTRW) {
        if (!a0) {
            return vce->cram[vce->cta].word & 0xFF;
        } else {
            u8 value = (vce->cram[vce->cta].word & 0x100) >> 8;

            vce->cta++;
            vce->cta &= CRAM_ADDR_MASK;

            return value;
        }
    }

    return MEM_UNDEFINED;
}

void pce_vce_write(HuC6260* vce, u32 addr, u8 value) {
    u8 vce_addr = addr & 0b110;
    u8 a0 = addr & 0b1;

    switch (vce_addr) {
    case REG_CR: {
        if (!a0) {
            _set_px_clock(vce, value & 0b11);
            vce->grayscale = value & 0x80;
        }

        break;
    }
    case REG_CTA: {
        if (!a0) {
            vce->cta = (vce->cta & 0x100) | value;
        } else {
            vce->cta = (vce->cta & 0xFF) | ((value & 0b1) << 8);
        }

        break;
    }
    case REG_CTRW: {
        if (!a0) {
            vce->cram[vce->cta].word = (vce->cram[vce->cta].word & 0x100) | value;
        } else {
            vce->cram[vce->cta].word = (vce->cram[vce->cta].word & 0xFF) | ((value & 0b1) << 8);

            vce->cta++;
            vce->cta &= CRAM_ADDR_MASK;
        }

        break;
    }
    }
}

void* pce_vce_getframe(HuC6260* vce) {
    if (vce->_last_vsync && !vce->_getframe_called) {
        vce->_getframe_called = true;
        return vce->_output_buf;
    } else {
        return NULL;
    }
}
