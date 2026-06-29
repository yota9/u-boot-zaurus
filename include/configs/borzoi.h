/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * borzoi board configuration
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 */

#ifndef __CONFIG_H
#define __CONFIG_H

#define CONFIG_MACH_TYPE		MACH_TYPE_BORZOI
#define CONFIG_CPU_PXA27X		1
#define CONFIG_BOARD_SIZE_LIMIT		0x13C000

#define CONFIG_PXA2XX_SKIP_DRAM_INIT 		true /* DRAM is inited by sharp bootloader */
#define PHYS_SDRAM_1			0xa0000000 /* SDRAM Bank #1 */
#define PHYS_SDRAM_1_SIZE		0x04000000 /* 64 MB */
#define CONFIG_SYS_SDRAM_BASE	PHYS_SDRAM_1

#define CONFIG_SYS_MEM_TOP_HIDE 0x100000 /* Reserve 1MB for stack below */
#define CONFIG_SYS_INIT_SP_ADDR 0xa3FFFF00
#define CONFIG_ENV_SIZE		0x40000 /* Default value */
#define CONFIG_SYS_MALLOC_LEN	(512 * 1024)

/* GPIO */
/* GPDR - direction */
#define CONFIG_SYS_GPDR0_VAL    0xDF984018
#define CONFIG_SYS_GPDR1_VAL    0xFCFFBD21
#define CONFIG_SYS_GPDR2_VAL    0x03A5FFFF
#define CONFIG_SYS_GPDR3_VAL    0x01E6198C
/* GAFR - alternate function */
#define CONFIG_SYS_GAFR0_L_VAL  0x00000140
#define CONFIG_SYS_GAFR0_U_VAL  0x59000050
#define CONFIG_SYS_GAFR1_L_VAL  0x6000000A
#define CONFIG_SYS_GAFR1_U_VAL  0xAAA5A0AA
#define CONFIG_SYS_GAFR2_L_VAL  0xAAAAAAAA
#define CONFIG_SYS_GAFR2_U_VAL  0x41005432
#define CONFIG_SYS_GAFR3_L_VAL  0x540133F5
#define CONFIG_SYS_GAFR3_U_VAL  0x00001405
/* GPSR - set output HIGH */
#define CONFIG_SYS_GPSR0_VAL    0x00104000
#define CONFIG_SYS_GPSR1_VAL    0x00000000
#define CONFIG_SYS_GPSR2_VAL    0x00000000
#define CONFIG_SYS_GPSR3_VAL    0x00600008
/* GPCR - set output LOW */
#define CONFIG_SYS_GPCR0_VAL    0x00080018
#define CONFIG_SYS_GPCR1_VAL    0x00003D20
#define CONFIG_SYS_GPCR2_VAL    0x02040000
#define CONFIG_SYS_GPCR3_VAL    0x01820004
/* PSSR - Power Manager Sleep Status Register, enable pins */
#define CONFIG_SYS_PSSR_VAL	0x30

/* Clock setup default values  */
#define CONFIG_SYS_CCCR	0x2000210
#define CONFIG_SYS_CKEN	0x580240

/* Enable full uart */
#define CONFIG_FFUART

/* Enable LCD */
#ifdef CONFIG_LCD
#define CONFIG_PXA_LCD
#define CONFIG_BORZOI_LCD
#define CONFIG_LCD_ROTATION
#define LCD_BPP  LCD_COLOR16
#endif

/* Enable keyboard */
#define CONFIG_KEYBOARD

/* Nand support */
#define CONFIG_SYS_NAND_BASE       0x0C000000
#define CONFIG_SYS_MAX_NAND_DEVICE 1
#define CONFIG_SYS_NAND_MAX_CHIPS  1
#define CONFIG_JFFS2_NAND
#define CONFIG_JFFS2_DEV "nand0"
#define CONFIG_JFFS2_PART_OFFSET  0x02700000   /* 39MB */

/* PCMCIA support */
#define __io(a) (a)
#define CONFIG_BORZOI_SLOT0_IS_CF
#define CONFIG_SYS_ATA_BASE_ADDR   0x2C000000
#define CONFIG_SYS_IDE_MAXBUS      2
#define CONFIG_SYS_IDE_MAXDEVICE   4 /* Master + slave for both buses */
#define CONFIG_SYS_ATA_IDE0_OFFSET 0
#define CONFIG_SYS_ATA_IDE1_OFFSET 0x10000000
#define CONFIG_SYS_ATA_STRIDE      1
#define CONFIG_SYS_ATA_DATA_OFFSET 0
#define CONFIG_SYS_ATA_REG_OFFSET  0
#define CONFIG_SYS_ATA_ALT_OFFSET  0x08
#define CONFIG_IDE_PREINIT
#define CONFIG_IDE_RESET

/* Enable ATAGS support */
#define CONFIG_SETUP_MEMORY_TAGS
#define CONFIG_CMDLINE_TAG
#define CONFIG_INITRD_TAG

/* Show bootmenu by default */
#define CONFIG_MENU_SHOW

/* Default boot settings */
#define CONFIG_SYS_LOAD_ADDR    0xa1000000
#define CONFIG_BOOTFILE   "/boot/zImage"

#define CONFIG_EXTRA_ENV_SETTINGS                           \
    "stdin=bkeyboard\0"                                     \
    "stdout=lcd\0"                                          \
    "stderr=lcd\0"                                          \
                                                            \
    "bootmenu_0=Boot HDD=load ide 2:3 ; bootz\0"            \
    "bootmenu_1=Boot SD=load mmc 0 ; bootz\0"               \
    "bootmenu_2=Boot CF=load ide 0 ; bootz\0"               \
    "bootmenu_3=Boot NAND=fsload; bootz\0"                  \
    "bootmenu_4=Boot USB=usb start; load usb 0 ; bootz\0"   \
    "bootmenu_5=Power off=reset\0"

#include "pxa-common.h"

#endif /* __CONFIG_H */
