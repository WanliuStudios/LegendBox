/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of Socket 370 (PGA370) machines.
 *
 * Authors: Miran Grca, <mgrca8@gmail.com>
 *
 *          Copyright 2016-2025 Miran Grca.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/mem.h>
#include <86box/io.h>
#include <86box/rom.h>
#include <86box/pci.h>
#include <86box/device.h>
#include <86box/chipset.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/sio.h>
#include <86box/hwm.h>
#include <86box/spd.h>
#include <86box/video.h>
#include "cpu.h"
#include <86box/machine.h>
#include <86box/clock.h>
#include <86box/sound.h>
#include <86box/snd_ac97.h>

int
machine_at_platinix2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/platinix2/P2_V23.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_bus_slot(0, 0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_bus_slot(0, 0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_bus_slot(0, 0x1e, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_bus_slot(0, 0x1f, PCI_CARD_SOUTHBRIDGE, 1, 2, 8, 4);
    /*
     * PlatiniX-2 BIOS $PIR: PCI1 is 02:02 on PIRQ[A-D] (60-63);
     * PCI2-6 are 02:03-07 on PIRQ[E-H] (68-6b).
     */
    pci_register_bus_slot(2, 0x02, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_bus_slot(2, 0x03, PCI_CARD_NORMAL,      5, 6, 7, 8);
    pci_register_bus_slot(2, 0x04, PCI_CARD_NORMAL,      6, 7, 8, 5);
    pci_register_bus_slot(2, 0x05, PCI_CARD_NORMAL,      7, 8, 5, 6);
    pci_register_bus_slot(2, 0x06, PCI_CARD_NORMAL,      8, 5, 6, 7);
    pci_register_bus_slot(2, 0x07, PCI_CARD_NORMAL,      5, 6, 7, 8);

    device_add(&intel_845_device);          /* Intel 845 MCH */
    device_add(&intel_ich2_device);         /* Intel ICH2 */
    device_add(&w83627hf_no_port_92_device); /* Winbond W83627HF */
    device_add(&sst_flash_49lf002_device);   /* SST 49LF002 2 Mbit Firmware Hub */
    intel_845_spd_init();                   /* SPD */
#if 0
    spd_register(SPD_TYPE_SDRAM, 0x7, 512); /* SPD */
#endif

    return ret;
}


/*
 * QDI L-I845Q (Legend QDI PLATINIX-8) -- a LEGEND-branded i845 board.
 *
 * The BIOS image is 512 KB and carries an "IMD$" OEM header at 0x000,
 * with the standard Award compressed block starting at 0x20000. It is
 * loaded whole into the top of the 1 MB address space so the Award
 * decompressor and BootBlock find the layout they expect.
 */
int
machine_at_li845q_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/li845q/L-I845Q.BIN",
                           0x00100000 - 524288, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_bus_slot(0, 0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_bus_slot(0, 0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_bus_slot(0, 0x1e, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_bus_slot(0, 0x1f, PCI_CARD_SOUTHBRIDGE, 1, 2, 8, 4);
    pci_register_bus_slot(2, 0x02, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_bus_slot(2, 0x03, PCI_CARD_NORMAL,      5, 6, 7, 8);
    pci_register_bus_slot(2, 0x04, PCI_CARD_NORMAL,      6, 7, 8, 5);
    pci_register_bus_slot(2, 0x05, PCI_CARD_NORMAL,      7, 8, 5, 6);

    device_add(&intel_845_device);           /* Intel 845 MCH */
    device_add(&intel_ich2_device);          /* Intel ICH2 */
    device_add(&w83627hf_no_port_92_device); /* Winbond W83627HF */
    device_add(&sst_flash_49lf004_device);   /* SST 49LF004 4 Mbit (512 KB) */
    intel_845_spd_init();                    /* SPD */

    return ret;
}

/*
 * QDI PlatiniX-2E (P6I845E) -- Socket 478, Intel 845E MCH + ICH2.
 *
 * 256 KB Award image loaded at 0xC0000. Board wiring is identical to the
 * PlatiniX 2 above; the only difference is the MCH variant. Verified to
 * run the complete Award POST sequence through 7F.
 */
int
machine_at_qdi_platinix2e_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/platinix2e/P2E_V21.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_bus_slot(0, 0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_bus_slot(0, 0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_bus_slot(0, 0x1e, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_bus_slot(0, 0x1f, PCI_CARD_SOUTHBRIDGE, 1, 2, 8, 4);
    pci_register_bus_slot(2, 0x02, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_bus_slot(2, 0x03, PCI_CARD_NORMAL,      5, 6, 7, 8);
    pci_register_bus_slot(2, 0x04, PCI_CARD_NORMAL,      6, 7, 8, 5);
    pci_register_bus_slot(2, 0x05, PCI_CARD_NORMAL,      7, 8, 5, 6);
    pci_register_bus_slot(2, 0x06, PCI_CARD_NORMAL,      8, 5, 6, 7);
    pci_register_bus_slot(2, 0x07, PCI_CARD_NORMAL,      5, 6, 7, 8);

    device_add(&intel_845e_device);          /* Intel 845E MCH */
    device_add(&intel_ich2_device);          /* Intel ICH2 */
    device_add(&w83627hf_no_port_92_device); /* Winbond W83627HF */
    device_add(&sst_flash_49lf002_device);   /* SST 49LF002 2 Mbit Firmware Hub */
    intel_845_spd_init();                    /* SPD */

    return ret;
}

/*
 * QDI SX2EP (P6I815EP) -- Socket 370, Intel 815EP MCH + ICH2.
 *
 * 512 KB Award image loaded at 0x80000. This is a Socket 370 board but it
 * lives here rather than in m_at_socket370.c, which is being used for the
 * Kaitian 2080 (i810T) bring-up and is off-limits for the moment. The BIOS
 * ID string ends in "...-i815-W83627-...", so the Super I/O is a Winbond
 * W83627HF rather than the NSC366 found on the Biostar M6TSL; the
 * "no port 92" variant is used because the ICH2 already provides one.
 * Verified to run the complete Award POST sequence through 7F.
 */
int
machine_at_qdi_sx2ep_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sx2ep/S2EPV13.BIN",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_bus_slot(0, 0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_bus_slot(0, 0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_bus_slot(0, 0x1e, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_bus_slot(0, 0x1f, PCI_CARD_SOUTHBRIDGE, 1, 2, 8, 4);
    pci_register_bus_slot(1, 0x01, PCI_CARD_AGP,         1, 2, 3, 4);
    pci_register_bus_slot(2, 0x03, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_bus_slot(2, 0x04, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_bus_slot(2, 0x05, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_bus_slot(2, 0x06, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_bus_slot(2, 0x07, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_bus_slot(2, 0x08, PCI_CARD_NORMAL,      2, 3, 4, 1);

    device_add(&intel_815ep_device);        /* Intel 815EP MCH */
    device_add(&intel_ich2_device);         /* Intel ICH2 */
    device_add(&w83627hf_no_port_92_device); /* Winbond W83627HF */
    device_add(&sst_flash_49lf004_device);  /* SST 4Mbit Firmware Hub */
    device_add(ics9xxx_get(ICS9250_08));    /* ICS Clock Chip */
    intel_815ep_spd_init();                 /* SPD */

    return ret;
}

/*
 * QDI Advance 10B (P6V694X) -- Socket 370, VIA Apollo Pro 133A (VT82C694X)
 * with the VT82C686B southbridge.
 *
 * 256 KB Award image loaded at 0xC0000. Board wiring is copied from the
 * Acorp 6VIA90AP, which pairs the same 694X and 686B. Like the SX2EP this
 * is a Socket 370 board living here rather than in m_at_socket370.c.
 * Verified to run the complete Award POST sequence.
 */
int
machine_at_qdi_advance10b_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_advance10b/A10BV45.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_apro133a_device);        /* VIA Apollo Pro 133A */
    device_add(&via_vt82c686b_device);       /* VIA VT82C686B */
    device_add(ics9xxx_get(ICS9250_18));     /* ICS Clock Chip */
    device_add(&sst_flash_39sf020_device);   /* SST 39SF020 2 Mbit (256 KB) */
    spd_register(SPD_TYPE_SDRAM, 0x7, 1024); /* SPD */

    return ret;
}

/*
 * QDI qdi_ba1 — Intel 430TX, Socket 7
 * ba1_v14.bin, 262144 bytes at 0xC0000.
 */
int
machine_at_qdi_ba1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_ba1/ba1_v14.bin",
                           0x00c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i430tx_device);
    device_add(&piix4e_device);
    device_add(&sst_flash_29ee020_device);
        device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}


/*
 * QDI qdi_kd7 — VIA Apollo MVP3, Socket 7
 * kd7_v15.bin, 262144 bytes at 0xC0000.
 */
int
machine_at_qdi_kd7_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_kd7/kd7_v15.bin",
                           0x00c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_mvp3_device);
    device_add(&via_vt82c586b_device);
    device_add(&sst_flash_29ee020_device);
        device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
spd_register(SPD_TYPE_SDRAM, 0x7, 512);

    return ret;
}


/*
 * QDI qdi_kudoz7 — VIA Apollo MVP3, Super Socket 7
 * kd7_v36.bin, 262144 bytes at 0xC0000.
 */
int
machine_at_qdi_kudoz7_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_kudoz7/kd7_v36.bin",
                           0x00c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_mvp3_device);
    device_add(&via_vt82c586b_device);
    device_add(&sst_flash_29ee020_device);
        device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
spd_register(SPD_TYPE_SDRAM, 0x7, 512);

    return ret;
}


/*
 * QDI qdi_legenxv — Intel 440LX, Slot 1
 * l5_v20sl.bin, 262144 bytes at 0xC0000.
 */
int
machine_at_qdi_legenxv_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_legenxv/l5_v20sl.bin",
                           0x00c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add(&sst_flash_29ee020_device);
        device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
spd_register(SPD_TYPE_SDRAM, 0x7, 512);

    return ret;
}


/*
 * QDI qdi_winnex1 — Intel 810, Socket 370
 * w1_v13s.bin, 524288 bytes at 0x80000.
 */
int
machine_at_qdi_winnex1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_winnex1/w1_v13s.bin",
                           0x0080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&intel_810_device);
    device_add(&intel_ich2_device);
    device_add(&sst_flash_49lf004_device);
        device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}


/*
 * QDI qdi_p7b — Intel 440BX, Slot 1
 * p7b_v16.bin, 262144 bytes at 0xC0000.
 */
int
machine_at_qdi_p7b_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_p7b/p7b_v16.bin",
                           0x00c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add(&sst_flash_29ee020_device);
        device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
spd_register(SPD_TYPE_SDRAM, 0x7, 512);

    return ret;
}


/*
 * QDI qdi_superb4v — VIA Apollo VP3, Socket 7
 * s4v_v12.bin, 262144 bytes at 0xC0000.
 */
int
machine_at_qdi_superb4v_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/qdi_superb4v/s4v_v12.bin",
                           0x00c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_vp3_device);
    device_add(&via_vt82c586b_device);
    device_add(&sst_flash_29ee020_device);
        device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
spd_register(SPD_TYPE_SDRAM, 0x7, 512);

    return ret;
}

