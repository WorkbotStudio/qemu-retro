/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Paradise VGA emulation
 *           PC2086, PC3086 use PVGA1A
 *           MegaPC uses W90C11A
 *
 * Authors: Sarah Walker, <https://pcem-emulator.co.uk/>
 *          Miran Grca, <mgrca8@gmail.com>
 *
 *          Copyright 2008-2019 Sarah Walker.
 *          Copyright 2016-2019 Miran Grca.
 */
// Ported by WorkbotStudio for qemu-retro

#include "qemu/osdep.h"
#include "qemu/module.h"
#include "qom/object.h"
#include "hw/char/parallel-isa.h"
#include "hw/display/vga_int.h"
#include "hw/core/qdev-properties.h"
#include "hw/core/qdev-properties-system.h"
#include "system/system.h"
#include "hw/printer/esc_p.h"
#include "hw/core/loader.h"
#include "qemu/datadir.h"
#include "qapi/error.h"
#include "vga_regs.h"
#include "qemu/units.h"
#include "system/reset.h"

#ifdef CONFIG_BROKEN_DEVICES

#define TYPE_PARADISE_VGA16 "paradise-vga16"

#define PR0A 0x9
#define PR0B 0xA
#define PR1 0xB
#define PR2 0xC
#define PR3 0xD
#define PR4 0xE
#define PR5 0xF

OBJECT_DECLARE_SIMPLE_TYPE(Vga16State, PARADISE_VGA16)

struct Vga16State
{
    ISADevice parent_obj;
    QemuConsole* con;
    MemoryRegion io;
    MemoryRegion memory_io;
    VGACommonState vga;
    // DIP switches
    bool monitor_timing;
    bool vga_mode;
    bool reserved;
    bool autosence;

    uint8_t status_dip;
    uint8_t status;

    // TODO: Everything after this comment is probably defined/implemented incorrectly, but that's fine for now.

    uint8_t compat_flags;

    uint8_t bankoffset_a;
    uint8_t bankoffset_b;
    uint32_t read_bank[4], write_bank[4];

    uint8_t mem_reg;

    uint8_t crt_control;

    uint8_t vid_reg;

    uint32_t decode_mask;
};

static inline bool vbe_enabled(VGACommonState *s)
{
    return s->vbe_regs[VBE_DISPI_INDEX_ENABLE] & VBE_DISPI_ENABLED;
}

static inline uint8_t sr(VGACommonState *s, int idx)
{
    return vbe_enabled(s) ? s->sr_vbe[idx] : s->sr[idx];
}

static uint32_t paradise_bank_offset(Vga16State *paradise, int alternate)
{
    uint32_t offset = (alternate ? paradise->bankoffset_b : paradise->bankoffset_a) << 12;

    return offset;
}

static void paradise_remap(Vga16State *paradise)
{
    VGACommonState *svga    = &paradise->vga;

    if (sr(svga, 0x11) & 0x80) {
        paradise->read_bank[0] = paradise_bank_offset(paradise, 0);
        paradise->read_bank[1] = paradise->read_bank[0] + 0x8000;

        paradise->write_bank[0] = paradise_bank_offset(paradise, 1);
        paradise->write_bank[1] = paradise->write_bank[0] + 0x8000;

        if ((svga->gr[6] & 0x0c) == 0x00) {
            paradise->read_bank[2] = paradise->read_bank[1] + 0x8000;
            paradise->read_bank[3] = paradise->read_bank[2] + 0x8000;
            paradise->write_bank[2] = paradise->write_bank[1] + 0x8000;
            paradise->write_bank[3] = paradise->write_bank[2] + 0x8000;
        } else {
            if (svga->gr[6] & 0x08) {
                paradise->read_bank[1] = paradise->read_bank[0];
                paradise->write_bank[1] = paradise->write_bank[0];
            }
            paradise->read_bank[2] = paradise->read_bank[0];
            paradise->read_bank[3] = paradise->read_bank[1];
            paradise->write_bank[2] = paradise->write_bank[0];
            paradise->write_bank[3] = paradise->write_bank[1];
        }
    } else if (paradise->mem_reg & 0x08) {
        if ((svga->gr[6] & 0x0c) == 0x00) {
            paradise->read_bank[0] = paradise_bank_offset(paradise, 1);
            paradise->read_bank[1] = paradise->read_bank[0] + 0x8000;
            paradise->read_bank[2] = paradise_bank_offset(paradise, 0);
            paradise->read_bank[3] = paradise->read_bank[2] + 0x8000;

            paradise->write_bank[0] = paradise_bank_offset(paradise, 1);
            paradise->write_bank[1] = paradise->write_bank[0] + 0x8000;
            paradise->write_bank[2] = paradise_bank_offset(paradise, 0);
            paradise->write_bank[3] = paradise->write_bank[2] + 0x8000;
       } else if ((svga->gr[6] & 0x0c) == 0x04) {
            paradise->read_bank[0] = paradise_bank_offset(paradise, 1);
            paradise->read_bank[1] = paradise_bank_offset(paradise, 0) + 0x8000;
            paradise->read_bank[2] = paradise->read_bank[0];
            paradise->read_bank[3] = paradise->read_bank[1];

            paradise->write_bank[0] = paradise_bank_offset(paradise, 1);
            paradise->write_bank[1] = paradise_bank_offset(paradise, 0) + 0x8000;
            paradise->write_bank[2] = paradise->write_bank[0];
            paradise->write_bank[3] = paradise->write_bank[1];
       } else {
            paradise->read_bank[0] = paradise_bank_offset(paradise, 1);
            paradise->read_bank[1] = paradise->read_bank[0];
            paradise->read_bank[2] = paradise->read_bank[0];
            paradise->read_bank[3] = paradise->read_bank[0];

            paradise->write_bank[0] = paradise_bank_offset(paradise, 1);
            paradise->write_bank[1] = paradise->write_bank[0];
            paradise->write_bank[2] = paradise->write_bank[0];
            paradise->write_bank[3] = paradise->write_bank[0];
       }
    } else {
        paradise->read_bank[0] = paradise_bank_offset(paradise, 0);
        paradise->read_bank[1] = paradise->read_bank[0] + 0x8000;

        paradise->write_bank[0] = paradise_bank_offset(paradise, 0);
        paradise->write_bank[1] = paradise->write_bank[0] + 0x8000;

        if ((svga->gr[6] & 0x0c) == 0x00) {
            paradise->read_bank[2] = paradise->read_bank[1] + 0x8000;
            paradise->read_bank[3] = paradise->read_bank[2] + 0x8000;
            paradise->write_bank[2] = paradise->write_bank[1] + 0x8000;
            paradise->write_bank[3] = paradise->write_bank[2] + 0x8000;
        } else {
            if (svga->gr[6] & 0x08) {
                paradise->read_bank[1] = paradise->read_bank[0];
                paradise->write_bank[1] = paradise->write_bank[0];
            }
            paradise->read_bank[2] = paradise->read_bank[0];
            paradise->read_bank[3] = paradise->read_bank[1];
            paradise->write_bank[2] = paradise->write_bank[0];
            paradise->write_bank[3] = paradise->write_bank[1];
        }
   }
    /* There are separate drivers for 1M and 512K/256K versions of the PVGA chips. */
    if ((paradise->mem_reg & 0xc0) < 0xc0) {
        paradise->read_bank[1] &= 0x7ffff;
        paradise->write_bank[1] &= 0x7ffff;
    } else {
        paradise->read_bank[1] &= (paradise->decode_mask | 0xfffff);
        paradise->write_bank[1] &= (paradise->decode_mask | 0xfffff);
    }
}

static void paradise_update_decode_mask(Vga16State *paradise)
{
    VGACommonState *svga = &paradise->vga;

    if (svga->cr[0x2f] & 0x02)
        paradise->decode_mask = 0x3ffff;
    else switch (paradise->mem_reg & 0xc0) {
        case 0x00: case 0x40:
            paradise->decode_mask = 0x3ffff;
            break;
        case 0x80:
            paradise->decode_mask = 0x7ffff;
            break;
        case 0xc0:
            /* PR18 bit 7 enables the second megabyte. */
            paradise->decode_mask = 0xfffff;
            break;
    }
}

static bool vga16_gfx_update(void* opaque)
{
    Vga16State* s = PARADISE_VGA16(opaque);

    uint32_t offset = s->vga.params.start_addr;
    s->vga.params.start_addr += (s->crt_control & 0x18) << 13;

    bool result = s->vga.hw_ops->gfx_update(&s->vga);

    s->vga.params.start_addr = offset;

    return result;
}

static void vga16_invalidate(void* opaque)
{
    Vga16State* s = PARADISE_VGA16(opaque);

    uint32_t offset = s->vga.params.start_addr;
    s->vga.params.start_addr += (s->crt_control & 0x18) << 13;

    s->vga.hw_ops->invalidate(&s->vga);

    s->vga.params.start_addr = offset;
}

static void vga16_text_update(void* opaque, uint32_t* text)
{
    Vga16State* s = PARADISE_VGA16(opaque);

    uint32_t offset = s->vga.params.start_addr;
    s->vga.params.start_addr += (s->crt_control & 0x18) << 13;

    s->vga.hw_ops->text_update(&s->vga, text);

    s->vga.params.start_addr = offset;
}

static const GraphicHwOps vga16_gfx_ops = {
    .gfx_update = vga16_gfx_update,
    .invalidate = vga16_invalidate,
    .text_update = vga16_text_update,
};

static uint64_t vga16_rd(void *opaque, hwaddr addr, unsigned size)
{
    Vga16State* s = PARADISE_VGA16(opaque);
    hwaddr offset = 0x3b0 + addr;
    
    if(offset == 0x3cf)
    {
        if(s->vga.gr_index < 0x9)
        {
            return vga_ioport_read(&s->vga, offset);
        }
        else
        {
            if(s->status & 0x10 && s->vga.gr_index != PR5)
            {
                printf("READING 0x%0x WHILE PROTECTED (Which returns 0xff)\n", s->vga.gr_index);
                return 0xff;
            }
            switch (s->vga.gr_index)
            {
            case PR0A:
                printf("READ BANK OFFSET A (Which returns 0x%0x)\n", s->bankoffset_a);
                return s->bankoffset_a;
            case PR0B:
                printf("READ BANK OFFSET B (Which returns 0x%0x)\n", s->bankoffset_b);
                return s->bankoffset_b;
            case PR1:
                printf("READ MEMORY FLAGS (Which returns 0x%0x)\n", s->mem_reg);
                return s->mem_reg;
            case PR2:
                printf("READ COMPATIBILITY FLAGS (Which returns 0x%0x)\n", s->compat_flags);
                return s->compat_flags;
            case PR3:
                printf("READ CRT CONTROL (Which returns 0x%0x)\n", s->crt_control);
                return s->crt_control;
            case PR4:
                printf("READ VIDEO CONTROL (Which returns 0x%0x)\n", s->vid_reg);
                return s->vid_reg;
            case PR5:
                printf("READ STATUS (Which returns 0x%0x)\n", s->status | s->status_dip);
                return s->status | s->status_dip;
            default:
                printf("READ 0x%0x (Which returns 0x%0x)\n", s->vga.gr_index, 0);
                return 0;
            }
        }
    }
    else
    {
        return vga_ioport_read(&s->vga, offset);
    }
}

extern const MemoryRegionOps vga16_mem_ops;

static void vga16_wr(void *opaque, hwaddr addr, uint64_t data, unsigned size)
{
    Vga16State* s = PARADISE_VGA16(opaque);
    hwaddr offset = 0x3b0 + addr;

    if(offset == 0x3cf)
    {
        if(s->vga.gr_index < 0x9)
        {
            vga_ioport_write(&s->vga, offset, data);
            if(s->vga.gr_index == VGA_GFX_MISC)
            {
                //s->vga.gr[VGA_GFX_MISC] |= 1;
                //printf("TEST: %s\n", (s->vga.gr[VGA_GFX_MISC] & 0x1) ? "GRAPHICS!" : "SHIT!");
                paradise_remap(s);
            }
        }
        else if(s->vga.gr_index == PR5 || ((s->status & 0x7) == 0x5))
        {
            switch (s->vga.gr_index)
            {
            case PR0A:
                printf("SET BANK OFFSET A TO 0x%0lx\n", data);
                s->bankoffset_a = data;
                paradise_remap(s);
                break;
            case PR0B:
                printf("SET BANK OFFSET B TO 0x%0lx\n", data);
                s->bankoffset_b = data;
                paradise_remap(s);
                break;
            case PR1:
                printf("SET MEMORY FLAGS TO 0x%0lx\n", data);
                s->mem_reg = data;
                paradise_update_decode_mask(s);
                paradise_remap(s);
                break;
            case PR2:
                printf("SET COMPATIBILITY FLAGS TO 0x%0lx\n", data);
                s->compat_flags = data;
                break;
            case PR3:
                printf("SET CRT CONTROL TO 0x%0lx\n", data);
                s->crt_control = data;
                break;
            case PR4:
                printf("SET VIDEO CONTROL TO 0x%0lx\n", data);
                s->vid_reg = data;
                break;
            case PR5:
                printf("SET STATUS TO 0x%0lx\n", (data & 0x17));
                s->status = (data & 0x17);
                break;
            default:
                printf("SET 0x%0x TO 0x%0lx\n", s->vga.gr_index, data);
                break;
            }
        }
        else
        {
            printf("SET WHILE READ PROTECTED (Tried to write 0x%0x)\n", s->vga.gr_index);
        }
    }
    else
    {
        vga_ioport_write(&s->vga, offset, data);
        if(offset == 0x3D5)
        {
            if(s->vga.cr_index < 0xe || s->vga.cr_index > 0x10)
            {
                if ((s->vga.cr_index == 0x2f) || (s->vga.cr_index == 0x3e)) {
                    paradise_update_decode_mask(s);
                    paradise_remap(s);
                }
            }
        }
    }
}

#define GET_PLANE(data, p) ((cpu_to_le32(data) >> ((p) * 8)) & 0xff)

static const uint32_t mask16[16] = {
    const_le32(0x00000000),
    const_le32(0x000000ff),
    const_le32(0x0000ff00),
    const_le32(0x0000ffff),
    const_le32(0x00ff0000),
    const_le32(0x00ff00ff),
    const_le32(0x00ffff00),
    const_le32(0x00ffffff),
    const_le32(0xff000000),
    const_le32(0xff0000ff),
    const_le32(0xff00ff00),
    const_le32(0xff00ffff),
    const_le32(0xffff0000),
    const_le32(0xffff00ff),
    const_le32(0xffffff00),
    const_le32(0xffffffff),
};

/* called for accesses between 0xa0000 and 0xc0000 */
static uint32_t vga16_mem_readb(VGACommonState *s, hwaddr addr, hwaddr offset, uint32_t decode_mask)
{
    int memory_map_mode, plane;
    uint32_t ret;

    /* convert to VGA memory offset */
    memory_map_mode = (s->gr[VGA_GFX_MISC] >> 2) & 3;
    addr &= 0x1ffff;
    switch(memory_map_mode) {
    case 0:
        break;
    case 1:
        if (addr >= 0x10000)
            return 0xff;
        addr += s->bank_offset;
        break;
    case 2:
        addr -= 0x10000;
        if (addr >= 0x8000)
            return 0xff;
        break;
    default:
    case 3:
        addr -= 0x18000;
        if (addr >= 0x8000)
            return 0xff;
        break;
    }

    addr = (addr & decode_mask) + offset;

    if (sr(s, VGA_SEQ_MEMORY_MODE) & VGA_SR04_CHN_4M) {
        /* chain4 mode */
        plane = addr & 3;
        addr &= ~3;
    } else if (s->gr[VGA_GFX_MODE] & VGA_GR05_HOST_ODD_EVEN) {
        /* odd/even mode (aka text mode mapping) */
        plane = (s->gr[VGA_GFX_PLANE_READ] & 2) | (addr & 1);
    } else {
        /* standard VGA latched access */
        plane = s->gr[VGA_GFX_PLANE_READ];
    }

    if (s->gr[VGA_GFX_MISC] & VGA_GR06_CHAIN_ODD_EVEN) {
        addr &= ~1;
    }

    /* Doubleword/word mode.  See comment in vga_mem_writeb */
    if (s->cr[VGA_CRTC_UNDERLINE] & VGA_CR14_DW) {
        addr >>= 2;
    } else if ((s->gr[VGA_GFX_MODE] & VGA_GR05_HOST_ODD_EVEN) &&
               (s->cr[VGA_CRTC_MODE] & VGA_CR17_WORD_BYTE) == 0) {
        addr >>= 1;
    }

    if (addr * sizeof(uint32_t) >= s->vram_size) {
        return 0xff;
    }

    if (s->sr[VGA_SEQ_MEMORY_MODE] & VGA_SR04_CHN_4M) {
        /* chain 4 mode: simplified access (but it should use the same
         * algorithms as below, see e.g. vga_mem_writeb's plane mask check).
         */
        return s->vram_ptr[(addr << 2) | plane];
    }

    s->latch = ((uint32_t *)s->vram_ptr)[addr];
    if (!(s->gr[VGA_GFX_MODE] & 0x08)) {
        /* read mode 0 */
        ret = GET_PLANE(s->latch, plane);
    } else {
        /* read mode 1 */
        ret = (s->latch ^ mask16[s->gr[VGA_GFX_COMPARE_VALUE]]) &
            mask16[s->gr[VGA_GFX_COMPARE_MASK]];
        ret |= ret >> 16;
        ret |= ret >> 8;
        ret = (~ret) & 0xff;
    }

    return ret;
}

/* called for accesses between 0xa0000 and 0xc0000 */
static void vga16_mem_writeb(VGACommonState *s, hwaddr addr, hwaddr offset, uint32_t val, uint32_t decode_mask)
{
    int memory_map_mode, write_mode, b, func_select, mask;
    uint32_t write_mask, bit_mask, set_mask;
    int plane = 0;

#ifdef DEBUG_VGA_MEM
    printf("vga: [0x" HWADDR_FMT_plx "] = 0x%02x\n", addr, val);
#endif
    /* convert to VGA memory offset */
    memory_map_mode = (s->gr[VGA_GFX_MISC] >> 2) & 3;
    addr &= 0x1ffff;
    switch(memory_map_mode) {
    case 0:
        break;
    case 1:
        if (addr >= 0x10000)
            return;
        addr += s->bank_offset;
        break;
    case 2:
        addr -= 0x10000;
        if (addr >= 0x8000)
            return;
        break;
    default:
    case 3:
        addr -= 0x18000;
        if (addr >= 0x8000)
            return;
        break;
    }

    addr = (addr & decode_mask) + offset;

    mask = sr(s, VGA_SEQ_PLANE_WRITE);
    if (sr(s, VGA_SEQ_MEMORY_MODE) & VGA_SR04_CHN_4M) {
        /* chain 4 mode : simplest access */
        plane = addr & 3;
        mask &= (1 << plane);
        addr &= ~3;
    } else {
        if ((sr(s, VGA_SEQ_MEMORY_MODE) & VGA_SR04_SEQ_MODE) == 0) {
            mask &= (addr & 1) ? 0x0a : 0x05;
        }
        if (s->gr[VGA_GFX_MISC] & VGA_GR06_CHAIN_ODD_EVEN) {
            addr &= ~1;
        }
    }

    /* Doubleword/word mode.  These should be honored when displaying,
     * not when reading/writing to memory!  For example, chain4 modes
     * use double-word mode and, on real hardware, would fetch bytes
     * 0,1,2,3, 16,17,18,19, 32,33,34,35, etc.  Text modes use word
     * mode and, on real hardware, would fetch bytes 0,1, 8,9, etc.
     *
     * QEMU instead shifted addresses on memory accesses because it
     * allows more optimizations (e.g. chain4_alias) and simplifies
     * the draw_line handlers. Unfortunately, there is one case where
     * the difference shows.  When fetching font data, accesses are
     * always in consecutive bytes, even if the text/attribute pairs
     * are done in word mode.  Hence, doing a right shift when operating
     * on font data is wrong.  So check the odd/even mode bits together with
     * word mode bit.  The odd/even read bit is 0 when reading font data,
     * and the odd/even write bit is 1 when writing it.
     */
    if (s->cr[VGA_CRTC_UNDERLINE] & VGA_CR14_DW) {
        addr >>= 2;
    } else if ((sr(s, VGA_SEQ_MEMORY_MODE) & VGA_SR04_SEQ_MODE) == 0 &&
               (s->cr[VGA_CRTC_MODE] & VGA_CR17_WORD_BYTE) == 0) {
        addr >>= 1;
    }

    if (addr * sizeof(uint32_t) >= s->vram_size) {
        return;
    }

    if (sr(s, VGA_SEQ_MEMORY_MODE) & VGA_SR04_CHN_4M) {
        if (mask) {
            s->vram_ptr[(addr << 2) | plane] = val;
#ifdef DEBUG_VGA_MEM
            printf("vga: chain4: [0x" HWADDR_FMT_plx "]\n", addr);
#endif
            s->plane_updated |= mask; /* only used to detect font change */
            memory_region_set_dirty(&s->vram, addr, 1);
        }
        return;
    }

    /* standard VGA latched access */
    write_mode = s->gr[VGA_GFX_MODE] & 3;
    switch(write_mode) {
    default:
    case 0:
        /* rotate */
        b = s->gr[VGA_GFX_DATA_ROTATE] & 7;
        val = ((val >> b) | (val << (8 - b))) & 0xff;
        val |= val << 8;
        val |= val << 16;

        /* apply set/reset mask */
        set_mask = mask16[s->gr[VGA_GFX_SR_ENABLE]];
        val = (val & ~set_mask) |
            (mask16[s->gr[VGA_GFX_SR_VALUE]] & set_mask);
        bit_mask = s->gr[VGA_GFX_BIT_MASK];
        break;
    case 1:
        val = s->latch;
        goto do_write;
    case 2:
        val = mask16[val & 0x0f];
        bit_mask = s->gr[VGA_GFX_BIT_MASK];
        break;
    case 3:
        /* rotate */
        b = s->gr[VGA_GFX_DATA_ROTATE] & 7;
        val = (val >> b) | (val << (8 - b));

        bit_mask = s->gr[VGA_GFX_BIT_MASK] & val;
        val = mask16[s->gr[VGA_GFX_SR_VALUE]];
        break;
    }

    /* apply logical operation */
    func_select = s->gr[VGA_GFX_DATA_ROTATE] >> 3;
    switch(func_select) {
    case 0:
    default:
        /* nothing to do */
        break;
    case 1:
        /* and */
        val &= s->latch;
        break;
    case 2:
        /* or */
        val |= s->latch;
        break;
    case 3:
        /* xor */
        val ^= s->latch;
        break;
    }

    /* apply bit mask */
    bit_mask |= bit_mask << 8;
    bit_mask |= bit_mask << 16;
    val = (val & bit_mask) | (s->latch & ~bit_mask);

do_write:
    /* mask data according to sr[2] */
    s->plane_updated |= mask; /* only used to detect font change */
    write_mask = mask16[mask];
    ((uint32_t *)s->vram_ptr)[addr] =
        (((uint32_t *)s->vram_ptr)[addr] & ~write_mask) |
        (val & write_mask);
#ifdef DEBUG_VGA_MEM
    printf("vga: latch: [0x" HWADDR_FMT_plx "] mask=0x%08x val=0x%08x\n",
           addr * 4, write_mask, val);
#endif
    memory_region_set_dirty(&s->vram, addr << 2, sizeof(uint32_t));
}

static uint64_t vga16_mem_read(void *opaque, hwaddr addr, unsigned size)
{
    Vga16State* s = PARADISE_VGA16(opaque);
    if ((s->vid_reg & 0x1) || (s->vga.ar[0x10] & 0x40)) {
        if (((s->vga.gr[6] & 0x0c) == 0x04) && (s->vga.cr[0x14] & 0x40) && ((s->vga.gr[0x0b] & 0xc0) == 0xc0) && !(s->vga.sr[0x4] & VGA_SR04_CHN_4M)) {
            hwaddr prev_addr  = addr & 3;
            hwaddr prev_addr2 = addr & 0xfffc;
            if (prev_addr == 3) {
                if ((addr & 0x30000) != 0x30000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            } else if (prev_addr == 2) {
                if ((addr & 0x30000) != 0x20000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            } else if (prev_addr == 1) {
                if ((addr & 0x30000) != 0x10000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            } else {
                if (addr & 0x30000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            }
        }
    }
    return vga16_mem_readb(&s->vga, addr, s->read_bank[(addr >> 15) & 3], s->decode_mask);
}

static void vga16_mem_write(void *opaque, hwaddr addr, uint64_t data, unsigned size)
{
    Vga16State* s = PARADISE_VGA16(opaque);
    if ((s->vid_reg & 0x1) || (s->vga.ar[0x10] & 0x40)) {
        if (((s->vga.gr[6] & 0x0c) == 0x04) && (s->vga.cr[0x14] & 0x40) && ((s->vga.gr[0x0b] & 0xc0) == 0xc0) && !(s->vga.sr[0x4] & VGA_SR04_CHN_4M)) {
            hwaddr prev_addr  = addr & 3;
            hwaddr prev_addr2 = addr & 0xfffc;
            if (prev_addr == 3) {
                if ((addr & 0x30000) != 0x30000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            } else if (prev_addr == 2) {
                if ((addr & 0x30000) != 0x20000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            } else if (prev_addr == 1) {
                if ((addr & 0x30000) != 0x10000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            } else {
                if (addr & 0x30000)
                    addr = (addr >> 16) | (prev_addr << 16) | prev_addr2;
            }
        }
    }
    vga16_mem_writeb(&s->vga, addr, s->write_bank[(addr >> 15) & 3], data, s->decode_mask);
}

static const MemoryRegionOps io_ops = {
    .read = vga16_rd,
    .write = vga16_wr,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 1,
        .max_access_size = 1,
    },
};

const MemoryRegionOps vga16_mem_ops = {
    .read = vga16_mem_read,
    .write = vga16_mem_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .impl = {
        .min_access_size = 1,
        .max_access_size = 1,
    },
};

static void vga16_realizefn(DeviceState *dev, Error **errp)
{
    ISADevice *isadev = ISA_DEVICE(dev);
    Vga16State* s = PARADISE_VGA16(dev);

    char* romfile = qemu_find_file(QEMU_FILE_TYPE_BIOS, "optional/vga-plus-16-vgabios.bin");
    if(romfile == NULL)
    {
        error_setg(errp, "Can't operate without ROM dump!\n"
            "required file(s):\n"
            "| 'vga-plus-16-vgabios.bin'\n"
            "(See ADDITIONAL-ROMS-GO-HERE.txt for more information)");
        return;
    }

    s->con = qemu_graphic_console_create(DEVICE(dev), 0, &vga16_gfx_ops, s);

    Object* obj = OBJECT(dev);
    if(!vga_common_init(&s->vga, obj, errp))
    {
        return;
    }
    // TODO: Yes? No? I don't know...
    //vga_init(&s->vga, obj, isa_address_space(isadev), isa_address_space_io(isadev), true);

    s->vga.legacy_address_space = isa_address_space(isadev);

    memory_region_init_io(&s->io, obj, &io_ops, s, "paradise-io", 0x30);
    memory_region_add_subregion(isa_address_space_io(isadev), 0x3b0, &s->io);

    memory_region_init_io(&s->memory_io, obj, &vga16_mem_ops, s,
                          "paradise-lowmem", 0x20000);
    memory_region_set_flush_coalesced(&s->memory_io);
    memory_region_add_subregion_overlap(isa_address_space(isadev),
                                        0x000a0000,
                                        &s->memory_io,
                                        1);

    s->vga.con = s->con;

    rom_add_vga(romfile);

    s->decode_mask   = (s->vga.vram_size_mb << 10) - 1;

    s->vga.cr[0x31] = 'W';
    s->vga.cr[0x32] = 'D';
    s->vga.cr[0x33] = '9';
    s->vga.cr[0x34] = '0';
    s->vga.cr[0x35] = 'C';

}

static void vga16_reset(DeviceState *dev)
{
    Vga16State* s = PARADISE_VGA16(dev);

    vga_common_reset(&s->vga);

    // Well, turning all of them to true sure gives an interesting result
    s->monitor_timing = true;
    s->vga_mode = false;
    s->reserved = false;
    s->autosence = false;
    s->status_dip = (s->monitor_timing << 7) | (s->vga_mode << 6) | (s->reserved << 5) | (s->autosence << 4);
    s->status = 0;

    s->mem_reg = s->autosence ? 0x2 : 0;
}

static void vga16_class_init(ObjectClass *oc, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(oc);

    dc->realize = vga16_realizefn;
    device_class_set_legacy_reset(dc, vga16_reset);
    set_bit(DEVICE_CATEGORY_DISPLAY, dc->categories);
}

static const TypeInfo vga16_type_info = {
    .name = TYPE_PARADISE_VGA16,
    .parent = TYPE_ISA_DEVICE,
    .instance_size = sizeof(Vga16State),
    .class_init = vga16_class_init
};

static void register_types(void)
{
    type_register_static(&vga16_type_info);
}

type_init(register_types);

#endif