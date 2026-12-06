/*
 * Lenovo Kaitian 2880 (Gigabyte GA-6IWMI OEM)
 *
 * North Bridge: Intel 810T (82810T GMCH)
 * South Bridge: Intel ICH/ICH0 (82801AA/82801AB)
 * Super I/O: Winbond W83977TF
 * BIOS: AwardBIOS 6.00PG, 512KB (Intel 82802AB FWH)
 * Notes: Lenovo OEM SLP string "Legend Dragon".
 *        BIOS file: 6iwmi.bin
 */

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include "cpu.h"
#include <86box/mem.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/pci.h>
#include <86box/plat_unused.h>
#include <86box/smram.h>
#include <86box/chipset.h>
#include <86box/spd.h>

/* 调试开关：需要看 PCI 寄存器访问日志时取消注释（日志写到 i810t.log）。 */
/* #define ENABLE_INTEL_810T_LOG */

#ifdef ENABLE_INTEL_810T_LOG
static FILE *i810t_logfile = NULL;

static void
i810t_log(const char *fmt, ...)
{
    va_list ap;

    if (i810t_logfile == NULL)
        i810t_logfile = fopen("i810t.log", "w");

    if (i810t_logfile != NULL) {
        va_start(ap, fmt);
        vfprintf(i810t_logfile, fmt, ap);
        va_end(ap);
        fflush(i810t_logfile);
    }
}
#else
#define i810t_log(...) do { } while (0)
#endif

/* Intel 810T 的 PCI 设备 ID: 北桥 = 7124h, 集成显卡 = 7125h */
#define I810T_NB_DEV_ID    0x7124
#define I810T_IGD_DEV_ID   0x7125

typedef struct intel_810t_t {
    uint8_t  pci_conf[256];      /* Function 0: Host Bridge / DRAM Controller */
    uint8_t  igd_conf[256];      /* Function 1: Internal Graphics Device */
    uint8_t  pci_slot;
    smram_t *smram;
} intel_810t_t;

/* ---------------- PCI Function 0/1 读写 ---------------- */

static void
intel_810t_write(int func, int addr, UNUSED(int len), uint8_t val, void *priv)
{
    intel_810t_t *dev = (intel_810t_t *) priv;

    i810t_log("[i810t] write func=%d addr=0x%02X val=0x%02X\n", func, addr, val);

    if (func == 0) {
        switch (addr) {
            case 0x50: /* GMCHCFG */
                dev->pci_conf[addr] = val & 0xef;
                break;

        case 0x51: /* PAM */
    dev->pci_conf[addr] = val & 0x0f;
    /* 根据 PAM 位重新映射 C0000h-FFFFFh 区域 */
    for (int i = 0; i < 4; i++) {
        uint8_t pam = (val >> (i * 2)) & 0x03;
        uint32_t base = 0xC0000 + (i * 0x4000);
        if (pam == 0x00) {
            /* 读走 PCI，写走 PCI */
            mem_set_mem_state_both(base, 0x4000, MEM_READ_EXTANY | MEM_WRITE_EXTANY);
        } else if (pam == 0x01) {
            /* 读走 DRAM，写走 PCI */
            mem_set_mem_state_both(base, 0x4000, MEM_READ_INTERNAL | MEM_WRITE_EXTANY);
        } else if (pam == 0x02) {
            /* 读走 PCI，写走 DRAM */
            mem_set_mem_state_both(base, 0x4000, MEM_READ_EXTANY | MEM_WRITE_INTERNAL);
        } else {
            /* 读写都走 DRAM */
            mem_set_mem_state_both(base, 0x4000, MEM_READ_INTERNAL | MEM_WRITE_INTERNAL);
        }
    }
        break;

            case 0x52: /* DRP - DRAM Row Population */
                dev->pci_conf[addr] = val;
                break;

            case 0x53: /* DRAMT - DRAM Timing */
                dev->pci_conf[addr] = val & 0x0f;
                break;

            case 0x54 ... 0x57: /* DRB - DRAM Row Boundaries */
                dev->pci_conf[addr] = val;
                break;

            case 0x58: /* FDHC - Fixed DRAM Hole Control */
                dev->pci_conf[addr] = val & 0x80;
                break;

            case 0x70:
                dev->pci_conf[addr] = val;
                break;

            case 0x72 ... 0x73: /* MISCC */
                dev->pci_conf[addr] = val;
                break;

            default:
                dev->pci_conf[addr] = val;
                break;
        }
    } else if (func == 1) {
        switch (addr) {
            case 0x04: /* PCICMD */
                dev->igd_conf[addr] = val & 0x03;
                break;

            case 0x10 ... 0x13: /* GMADR */
                dev->igd_conf[addr] = val;
                break;

            case 0x14 ... 0x17: /* MMADR */
                dev->igd_conf[addr] = val;
                break;

            default:
                dev->igd_conf[addr] = val;
                break;
        }
    }
}

static uint8_t
intel_810t_read(int func, int addr, UNUSED(int len), void *priv)
{
    intel_810t_t *dev = (intel_810t_t *) priv;

    if (func == 0) {
        i810t_log("[i810t] read  func=0 addr=0x%02X\n", addr);

        return dev->pci_conf[addr];
    } else if (func == 1) {
        i810t_log("[i810t] read  func=1 addr=0x%02X\n", addr);
        return dev->igd_conf[addr];
    }

    return 0xff;
}

/* ---------------- 初始化与重置 ---------------- */

static void
intel_810t_reset(void *priv)
{
    intel_810t_t *dev = (intel_810t_t *) priv;

    memset(dev->pci_conf, 0x00, sizeof(dev->pci_conf));
    memset(dev->igd_conf, 0x00, sizeof(dev->igd_conf));

    /* Function 0: Host Bridge */
    dev->pci_conf[0x00] = 0x86;
    dev->pci_conf[0x01] = 0x80;
    dev->pci_conf[0x02] = I810T_NB_DEV_ID & 0xff;
    dev->pci_conf[0x03] = (I810T_NB_DEV_ID >> 8) & 0xff;
    dev->pci_conf[0x04] = 0x06;
    dev->pci_conf[0x06] = 0x90;
    dev->pci_conf[0x08] = 0x02;
    dev->pci_conf[0x0b] = 0x06;
    dev->pci_conf[0x0e] = 0x00;
    dev->pci_conf[0x50] = 0x40;
    dev->pci_conf[0x72] = 0x02;

    /* Function 1: Internal Graphics Device */
    dev->igd_conf[0x00] = 0x86;
    dev->igd_conf[0x01] = 0x80;
    dev->igd_conf[0x02] = I810T_IGD_DEV_ID & 0xff;
    dev->igd_conf[0x03] = (I810T_IGD_DEV_ID >> 8) & 0xff;
    dev->igd_conf[0x0b] = 0x03;
    dev->igd_conf[0x0e] = 0x00;
    dev->igd_conf[0x3d] = 0x01;
    dev->igd_conf[0x34] = 0xdc;

    /* DRB（DRAM Row Boundaries）必须由 SPD 模块统一写入，
       否则 BIOS 读到的内存容量是错的，会在 POST C5 阶段（把 BIOS
       影子拷贝到 E0000-FFFFF）卡死。 */
    spd_write_drbs_intel_815ep(dev->pci_conf);
}

static void
intel_810t_close(void *priv)
{
    intel_810t_t *dev = (intel_810t_t *) priv;

    if (dev->smram)
        smram_del(dev->smram);
    free(dev);
}

static void *
intel_810t_init(UNUSED(const device_t *info))
{
    intel_810t_t *dev = (intel_810t_t *) calloc(1, sizeof(intel_810t_t));

    cpu_set_pci_speed(33333333);

    pci_add_card(PCI_ADD_NORTHBRIDGE, intel_810t_read, intel_810t_write, dev, &dev->pci_slot);

    dev->smram = smram_add();

    cpu_cache_int_enabled = 1;
    cpu_cache_ext_enabled = 1;
    cpu_update_waitstates();

    intel_810t_reset(dev);
    return dev;
}

const device_t intel_810t_device = {
    .name          = "Intel 810T",
    .internal_name = "intel_810t",
    .flags         = DEVICE_PCI,
    .local         = 0,
    .init          = intel_810t_init,
    .close         = intel_810t_close,
    .reset         = intel_810t_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};