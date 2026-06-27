/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Borzoi board configuration
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 */

#include <asm/io.h>
#include <asm/arch/regs-mmc.h>
#include <common.h>
#include <lcd.h>

#include "board.h"

DECLARE_GLOBAL_DATA_PTR;

int dram_init(void)
{
    gd->ram_size = PHYS_SDRAM_1_SIZE;
    return 0;
}

int board_init(void)
{
	gd->bd->bi_arch_number = MACH_TYPE_BORZOI;
	/* Preserve first page data passed by 1st stage sharp bootloader:
	 * 0xa0000100 Original param_struct
	 * 0xa0000a00 Sharp param block
	 */
	gd->bd->bi_boot_params = 0xa0001000;

    /* TODO LCD fb is in cacheble zone */
    lcd_set_flush_dcache(1);

    scoop_init();

    return 0;
}

#ifdef	CONFIG_CMD_MMC
int board_mmc_init(bd_t *bis)
{
	set_scoop_gpio(SCP_SD_CF_POWER);
	mdelay(5);
    set_scoop_cpr(SCP_CPR_SD_3V);
	pxa_mmc_register(0);
	return 0;
}
#endif
