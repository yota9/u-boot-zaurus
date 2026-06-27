/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 */

#ifndef __BORZOI_BOARD_H
#define __BORZOI_BOARD_H  1

/* SCOOP */
#define SCP_GPCR_PA22	( 1 << 12 )
#define SCP_GPCR_PA21	( 1 << 11 )
#define SCP_GPCR_PA20	( 1 << 10 )
#define SCP_GPCR_PA19	( 1 << 9 )
#define SCP_GPCR_PA18	( 1 << 8 )
#define SCP_GPCR_PA17	( 1 << 7 )
#define SCP_GPCR_PA16	( 1 << 6 )
#define SCP_GPCR_PA15	( 1 << 5 )
#define SCP_GPCR_PA14	( 1 << 4 )
#define SCP_GPCR_PA13	( 1 << 3 )
#define SCP_GPCR_PA12	( 1 << 2 )
#define SCP_GPCR_PA11	( 1 << 1 )
/* SCOOP 1 */
#define SCP_LED_GREEN		SCP_GPCR_PA11
#define SCP_JK_B		SCP_GPCR_PA12
#define SCP_CHRG_ON		SCP_GPCR_PA13
#define SCP_MUTE_L		SCP_GPCR_PA14
#define SCP_MUTE_R		SCP_GPCR_PA15
#define SCP_SD_CF_POWER	SCP_GPCR_PA16
#define SCP_LED_ORANGE		SCP_GPCR_PA17
#define SCP_JK_A		SCP_GPCR_PA18
#define SCP_ADC_TEMP_ON		SCP_GPCR_PA19
/* CPR (Card Power Register) */
#define SCP_CPR_SD_3V   (1 << 2)

/* SCOOP 2 */
#define SCP2_IR_ON		SCP_GPCR_PA11
#define SCP2_AKIN_PULLUP	SCP_GPCR_PA12
#define SCP2_RESERVED_1		SCP_GPCR_PA13
#define SCP2_RESERVED_2		SCP_GPCR_PA14
#define SCP2_RESERVED_3		SCP_GPCR_PA15
#define SCP2_RESERVED_4		SCP_GPCR_PA16
#define SCP2_BACKLIGHT_CONT	SCP_GPCR_PA17
#define SCP2_BACKLIGHT_ON	SCP_GPCR_PA18
#define SCP2_MIC_BIAS		SCP_GPCR_PA19

void scoop_init(void);
unsigned short set_scoop_gpio(unsigned short bit);
unsigned short reset_scoop_gpio(unsigned short bit);
unsigned short set_scoop_cpr(unsigned short bit);
unsigned short set_scoop2_gpio(unsigned short bit);
unsigned short reset_scoop2_gpio(unsigned short bit);

#endif /* __BORZOI_BOARD_H  */
