/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Borzoi Sharp Companion Chip configuration
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 *
 * Based on linux corgi.c
 * Copyright: Lineo Japan Inc.
 */

#include "board.h"

#define SCP_MCR  0x00 /* Mode Control Register */
#define SCP_CDR  0x04 /* Clock Divider Register */
#define SCP_CSR  0x08 /* Card Status Register */
#define SCP_CPR  0x0C /* Card Power Register */
#define SCP_CCR  0x10 /* Card Control Register */
#define SCP_IRR  0x14 /* Interrupt Routing Register */
#define SCP_IRM  0x14 /* Interrupt Request Mask */
#define SCP_IMR  0x18 /* Interrupt Mask Register */
#define SCP_ISR  0x1C /* Interrupt Status Register */
#define SCP_GPCR 0x20 /* General Purpose Control Register */
#define SCP_GPWR 0x24 /* General Purpose Write Register */
#define SCP_GPRR 0x28 /* General Purpose Read Register */

/* SCOOP 1 */
#define SCOOP1_BASE 0x10800000
#define SCP_REG(adr) (*(volatile unsigned short*)(SCOOP1_BASE+(adr)))
#define SCP_REG_MCR SCP_REG(SCP_MCR)
#define SCP_REG_CDR SCP_REG(SCP_CDR)
#define SCP_REG_CSR SCP_REG(SCP_CSR)
#define SCP_REG_CPR SCP_REG(SCP_CPR)
#define SCP_REG_CCR SCP_REG(SCP_CCR)
#define SCP_REG_IRR SCP_REG(SCP_IRR)
#define SCP_REG_IRM SCP_REG(SCP_IRM)
#define SCP_REG_IMR SCP_REG(SCP_IMR)
#define SCP_REG_ISR SCP_REG(SCP_ISR)
#define SCP_REG_GPCR SCP_REG(SCP_GPCR)
#define SCP_REG_GPWR SCP_REG(SCP_GPWR)
#define SCP_REG_GPRR SCP_REG(SCP_GPRR)

/* GPIO Direction   1 : output mode / 0:input mode */
#define SCP_IO_DIR	( SCP_LED_GREEN | SCP_JK_B | SCP_CHRG_ON | \
			  SCP_MUTE_L | SCP_MUTE_R | SCP_LED_ORANGE | \
			  SCP_SD_CF_POWER | SCP_JK_A | SCP_ADC_TEMP_ON )
#define SCP_IO_OUT	( SCP_CHRG_ON | SCP_MUTE_L | SCP_MUTE_R )

/* SCOOP 2 */
#define SCOOP2_BASE 0x08800040
#define SCP2_REG(adr) (*(volatile unsigned short*)(SCOOP2_BASE+(adr)))
#define SCP2_REG_MCR  SCP2_REG(SCP_MCR)
#define SCP2_REG_CDR  SCP2_REG(SCP_CDR)
#define SCP2_REG_CSR  SCP2_REG(SCP_CSR)
#define SCP2_REG_CPR  SCP2_REG(SCP_CPR)
#define SCP2_REG_CCR  SCP2_REG(SCP_CCR)
#define SCP2_REG_IRR  SCP2_REG(SCP_IRR)
#define SCP2_REG_IRM  SCP2_REG(SCP_IRM)
#define SCP2_REG_IMR  SCP2_REG(SCP_IMR)
#define SCP2_REG_ISR  SCP2_REG(SCP_ISR)
#define SCP2_REG_GPCR SCP2_REG(SCP_GPCR)
#define SCP2_REG_GPWR SCP2_REG(SCP_GPWR)
#define SCP2_REG_GPRR SCP2_REG(SCP_GPRR)

/* GPIO Direction   1 : outpu mode / 0:input mode */
#define SCP2_IO_DIR	( SCP2_IR_ON | SCP2_AKIN_PULLUP | \
			  SCP2_RESERVED_1 | SCP2_RESERVED_2 | \
			  SCP2_RESERVED_3 | SCP2_RESERVED_4 | \
			  SCP2_BACKLIGHT_CONT | SCP2_BACKLIGHT_ON | \
			  SCP2_MIC_BIAS )

#define SCP2_IO_OUT	( SCP2_IR_ON | SCP2_AKIN_PULLUP | \
                          SCP2_RESERVED_1 )

#define SCP_INIT_DATA(adr,dat)	(((adr)<<16)|(dat))
#define SCP_INIT_DATA_END	((unsigned long)-1)

static void scoop1_init(void) {
	static const unsigned long scp_init[] =
	{
		SCP_INIT_DATA(SCP_MCR,0x0140),  // 00
		SCP_INIT_DATA(SCP_MCR,0x0100),
		SCP_INIT_DATA(SCP_CDR,0x0000),  // 04
		SCP_INIT_DATA(SCP_CPR,0x0000),  // 0C
		SCP_INIT_DATA(SCP_CCR,0x0000),  // 10
		SCP_INIT_DATA(SCP_IMR,0x0000),  // 18
		SCP_INIT_DATA(SCP_IRM,0x00FF),  // 14
		SCP_INIT_DATA(SCP_ISR,0x0000),  // 1C
		SCP_INIT_DATA(SCP_IRM,0x0000),
		SCP_INIT_DATA(SCP_GPCR,SCP_IO_DIR),  // 20
		SCP_INIT_DATA(SCP_GPWR,SCP_IO_OUT),  // 24
		SCP_INIT_DATA_END
	};
	for(int i = 0; scp_init[i] != SCP_INIT_DATA_END; i++) {
		int adr = scp_init[i] >> 16;
		SCP_REG(adr) = scp_init[i] & 0xFFFF;
	}
}


static void scoop2_init(void)
{
  static const unsigned long scp2_init[] =
  {
    SCP_INIT_DATA(SCP_MCR,0x0140),  // 00
    SCP_INIT_DATA(SCP_MCR,0x0100),
    SCP_INIT_DATA(SCP_CDR,0x0000),  // 04
    SCP_INIT_DATA(SCP_CPR,0x0000),  // 0C
    SCP_INIT_DATA(SCP_CCR,0x0000),  // 10
    SCP_INIT_DATA(SCP_IMR,0x0000),  // 18
    SCP_INIT_DATA(SCP_IRM,0x00FF),  // 14
    SCP_INIT_DATA(SCP_ISR,0x0000),  // 1C
    SCP_INIT_DATA(SCP_IRM,0x0000),
    SCP_INIT_DATA(SCP_GPCR,SCP2_IO_DIR),  // 20
    SCP_INIT_DATA(SCP_GPWR,SCP2_IO_OUT),  // 24
    SCP_INIT_DATA_END
  };

  for(int i = 0; scp2_init[i] != SCP_INIT_DATA_END; i++) {
      int adr = scp2_init[i] >> 16;
      SCP2_REG(adr) = scp2_init[i] & 0xFFFF;
  }
}

unsigned short set_scoop_gpio(unsigned short bit)
{
	unsigned short gpio_bit;
	gpio_bit = SCP_REG_GPWR | bit;
	SCP_REG_GPWR = gpio_bit;
	return gpio_bit;
}

unsigned short reset_scoop_gpio(unsigned short bit)
{
	unsigned short gpio_bit;
	gpio_bit = SCP_REG_GPWR & ~bit;
	SCP_REG_GPWR = gpio_bit;
	return gpio_bit;
}

unsigned short set_scoop_cpr(unsigned short bit)
{
  unsigned short cpr_bit;
	cpr_bit = SCP_REG_CPR | bit;
  SCP_REG_CPR = cpr_bit;
  return cpr_bit;
}

unsigned short reset_scoop_cpr(unsigned short bit)
{
  unsigned short cpr_bit;
  cpr_bit = SCP_REG_CPR & ~bit;
  SCP_REG_CPR = cpr_bit;
  return cpr_bit;
}

unsigned short scoop_card_control(unsigned short val)
{
  return SCP_REG_CCR = val;
}

unsigned short scoop_card_status(void)
{
  /* Clear pending interrupts */
  SCP_REG_IRM = 0x00FF;
  SCP_REG_ISR = 0x0000;
  SCP_REG_IRM = 0x0000;
  return SCP_REG_CSR;
}

unsigned short set_scoop2_gpio(unsigned short bit)
{
  unsigned short gpio_bit;
  gpio_bit = SCP2_REG_GPWR | bit;
  SCP2_REG_GPWR = gpio_bit;
  return gpio_bit;
}

unsigned short reset_scoop2_gpio(unsigned short bit)
{
  unsigned short gpio_bit;
  gpio_bit = SCP2_REG_GPWR & ~bit;
  SCP2_REG_GPWR = gpio_bit;
  return gpio_bit;
}

unsigned short set_scoop2_cpr(unsigned short bit)
{
  unsigned short cpr_bit;
	cpr_bit = SCP2_REG_CPR | bit;
  SCP2_REG_CPR = cpr_bit;
  return cpr_bit;
}

unsigned short reset_scoop2_cpr(unsigned short bit)
{
  unsigned short cpr_bit;
  cpr_bit = SCP2_REG_CPR & ~bit;
  SCP2_REG_CPR = cpr_bit;
  return cpr_bit;
}

unsigned short scoop2_card_control(unsigned short val)
{
  return SCP2_REG_CCR = val;
}

unsigned short scoop2_card_status(void)
{
  /* Clear pending interrupts */
  SCP2_REG_IRM = 0x00FF;
  SCP2_REG_ISR = 0x0000;
  SCP2_REG_IRM = 0x0000;
  return SCP2_REG_CSR;
}

void scoop_init(void)
{
    scoop1_init();
    scoop2_init();
}
