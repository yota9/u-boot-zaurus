/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Borzoi LCD panel initialization
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 *
 * Based on linux corgi_ldc driver.
 * Copyright (c) 2004-2006 Richard Purdie
 */

#include <common.h>
#include <asm/io.h>
#include <asm/arch/pxa-regs.h>

#include "board.h"

#define SSP2_BASE         0x41700000
#define SSP2_SSCR0_REG    (SSP2_BASE + 0x00)
#define SSP2_SSCR1_REG    (SSP2_BASE + 0x04)
#define SSP2_SSSR_REG     (SSP2_BASE + 0x08)
#define SSP2_SSDR_REG     (SSP2_BASE + 0x10)

#define SSSR_TNF    (1 << 2)   /* Tx FIFO Not Full */
#define SSSR_RNE    (1 << 3)   /* Rx FIFO Not Empty */
#define SSSR_BSY    (1 << 4)   /* Busy */

/* LCD Timgin Generator regs */
#define RESCTL_ADRS     0x00
#define PHACTRL_ADRS    0x01
#define DUTYCTRL_ADRS   0x02
#define POWERREG0_ADRS  0x03
#define POWERREG1_ADRS  0x04
#define GPOR3_ADRS      0x05
#define PICTRL_ADRS     0x06
#define POLCTRL_ADRS    0x07

/* RESCTL */
#define RESCTL_QVGA     0x01
#define RESCTL_VGA      0x00

/* POWERREG1 */
#define POWER1_VW_ON    0x01   /* VW Supply FET ON */
#define POWER1_GVSS_ON  0x02   /* GVSS(-8V) Power Supply ON */
#define POWER1_VDD_ON   0x04   /* VDD(8V),SVSS(-4V) Power Supply ON */
#define POWER1_VW_OFF   0x00
#define POWER1_GVSS_OFF 0x00
#define POWER1_VDD_OFF  0x00

/* POWERREG0 */
#define POWER0_COM_DCLK 0x01   /* COM Voltage DAC Serial Data Clock */
#define POWER0_COM_DOUT 0x02   /* COM Voltage DAC Serial Data Out */
#define POWER0_DAC_ON   0x04   /* DAC Power Supply ON */
#define POWER0_COM_ON   0x08   /* COM Power Supply ON */
#define POWER0_VCC5_ON  0x10   /* VCC5 Power Supply ON */
#define POWER0_DAC_OFF  0x00
#define POWER0_COM_OFF  0x00
#define POWER0_VCC5_OFF 0x00

/* PICTRL */
#define PICTRL_INIT_STATE      0x01
#define PICTRL_INIOFF          0x02
#define PICTRL_POWER_DOWN      0x04
#define PICTRL_COM_SIGNAL_OFF  0x08
#define PICTRL_DAC_SIGNAL_OFF  0x10

/* POLCTRL */
#define POLCTRL_SYNC_POL_FALL  0x01
#define POLCTRL_EN_POL_FALL    0x02
#define POLCTRL_DATA_POL_FALL  0x04
#define POLCTRL_SYNC_ACT_H     0x08
#define POLCTRL_EN_ACT_L       0x10
#define POLCTRL_SYNC_POL_RISE  0x00
#define POLCTRL_EN_POL_RISE    0x00
#define POLCTRL_DATA_POL_RISE  0x00
#define POLCTRL_SYNC_ACT_L     0x00
#define POLCTRL_EN_ACT_H       0x00

#define GPIO_LCDCON_CS  53

#define SHARPSL_PARAM_BASE   0xa0000a00
#define SHARP_MAGIC_CHG(a,b,c,d)   (((d)<<24)|((c)<<16)|((b)<<8)|(a))
#define COMADJ_MAGIC         SHARP_MAGIC_CHG('C','M','A','D')
#define PHAD_MAGIC           SHARP_MAGIC_CHG('P','H','A','D')
#define DEFAULT_COMADJ       125
#define PHACTRL_PHASE_MANUAL 0x01

struct sharpsl_param_info {
	unsigned int comadj_keyword, comadj;
	unsigned int uuid_keyword; unsigned char uuid[16];
	unsigned int touch_keyword, touch_xp, touch_yp, touch_xd, touch_yd;
	unsigned int adadj_keyword, adadj;
	unsigned int phad_keyword, phadadj;
} __attribute__((packed));

static int get_comadj(void)
{
	struct sharpsl_param_info *p = (void *)SHARPSL_PARAM_BASE;
	if (p->comadj_keyword == COMADJ_MAGIC)
		return p->comadj;
	return DEFAULT_COMADJ;
}

static int get_phadadj(void)
{
	struct sharpsl_param_info *p = (void *)SHARPSL_PARAM_BASE;
	if (p->phad_keyword == PHAD_MAGIC)
		return PHACTRL_PHASE_MANUAL | ((p->phadadj & 0xf) << 1);
	return PHACTRL_PHASE_MANUAL;
}

static void ssp_init(void)
{
    writel(readl(CKEN) | CKEN3_SSP, CKEN); // SSP2 enable
    writel(0x01ab, SSP2_SSCR0_REG);
    writel(0,      SSP2_SSCR1_REG);
}

static void ssp_write(uint8_t byte)
{
    /* Wait for TX FIFO slot */
    while (!(readl(SSP2_SSSR_REG) & SSSR_TNF))
        ;

    writel((uint32_t)byte, SSP2_SSDR_REG);

    /* DRAIN RX FIFO  */
    while (!(readl(SSP2_SSSR_REG) & SSSR_RNE))
        ;

    /* discard received byte */
    (void)readl(SSP2_SSDR_REG);
}

/* CS GPIO53, active LOW */
static void lcdtg_cs(int active)
{
	if (active)
		writel(GPIO_bit(GPIO_LCDCON_CS), GPCR(GPIO_LCDCON_CS)); /* low = select */
	else
		writel(GPIO_bit(GPIO_LCDCON_CS), GPSR(GPIO_LCDCON_CS)); /* high */
}

static void lcdtg_send(int reg, uint8_t val)
{
	uint8_t cmd = ((reg & 0x07) << 5) | (val & 0x1f);
	lcdtg_cs(1);
	ssp_write(cmd);
	lcdtg_cs(0);
	udelay(10);
}

static void i2c_send(uint8_t data)
{
	lcdtg_send(POWERREG0_ADRS, data);
	udelay(10);
}

static void i2c_bit(uint8_t data)
{
	i2c_send(data);
	i2c_send(data | POWER0_COM_DCLK);
	i2c_send(data);
}

static void i2c_start(uint8_t base)
{
	i2c_send(base | POWER0_COM_DCLK | POWER0_COM_DOUT);
	i2c_send(base | POWER0_COM_DCLK);
	i2c_send(base);
}

static void i2c_stop(uint8_t base)
{
	i2c_send(base);
	i2c_send(base | POWER0_COM_DCLK);
	i2c_send(base | POWER0_COM_DCLK | POWER0_COM_DOUT);
}

static void i2c_byte(uint8_t base, uint8_t val)
{
	int i;
	for (i = 0; i < 8; i++) {
		if (val & 0x80)
			i2c_bit(base | POWER0_COM_DOUT);
		else
			i2c_bit(base);
		val <<= 1;
	}
}

static void i2c_wait_ack(uint8_t base)
{
	i2c_bit(base);
}

static void set_common_voltage(uint8_t base, uint8_t comadj)
{
	i2c_start(base);
	i2c_byte(base, 0x9c);
	i2c_wait_ack(base);
	i2c_byte(base, 0x00);
	i2c_wait_ack(base);
	i2c_byte(base, comadj);
	i2c_wait_ack(base);
	i2c_stop(base);
}

static void enable_backlight(void)
{
    #define SetBacklightVR(a)   if (a) {reset_scoop2_gpio(SCP2_BACKLIGHT_CONT);} else {set_scoop2_gpio(SCP2_BACKLIGHT_CONT);}
    #define SetBacklightOn(a)   if (a) {set_scoop2_gpio(SCP2_BACKLIGHT_ON);} else {reset_scoop2_gpio(SCP2_BACKLIGHT_ON);}

    /* Maximum PWM for brightness */
    lcdtg_send(DUTYCTRL_ADRS, 0x11);
    SetBacklightVR(1);
    SetBacklightOn(1);

    #undef SetBacklightOn
    #undef SetBacklightVR
}

static void borzoi_panel_power_on(void)
{
	ssp_init();

	/* Initialize Internal Logic & Port */
	lcdtg_send(PICTRL_ADRS,
		   PICTRL_POWER_DOWN | PICTRL_INIOFF | PICTRL_INIT_STATE |
		   PICTRL_COM_SIGNAL_OFF | PICTRL_DAC_SIGNAL_OFF);

	lcdtg_send(POWERREG0_ADRS,
		   POWER0_COM_DCLK | POWER0_COM_DOUT | POWER0_DAC_OFF |
		   POWER0_COM_OFF | POWER0_VCC5_OFF);

	lcdtg_send(POWERREG1_ADRS,
		   POWER1_VW_OFF | POWER1_GVSS_OFF | POWER1_VDD_OFF);

	/* VDD(+8V), SVSS(-4V) ON */
	lcdtg_send(POWERREG1_ADRS,
		   POWER1_VW_OFF | POWER1_GVSS_OFF | POWER1_VDD_ON);
	mdelay(3);

	/* DAC ON */
	lcdtg_send(POWERREG0_ADRS,
		   POWER0_COM_DCLK | POWER0_COM_DOUT | POWER0_DAC_ON |
		   POWER0_COM_OFF | POWER0_VCC5_OFF);

	/* INIB = H, INI = L (PICTL[0]=H, [1]=[2]=[4]=L) */
	lcdtg_send(PICTRL_ADRS,
		   PICTRL_INIT_STATE | PICTRL_COM_SIGNAL_OFF);

	/* Set Common Voltage (M62332FP via pseudo-I2C) */
	set_common_voltage(POWER0_DAC_ON | POWER0_COM_OFF | POWER0_VCC5_OFF,
			   get_comadj());

	/* VCC5 ON, DAC ON */
	lcdtg_send(POWERREG0_ADRS,
		   POWER0_COM_DCLK | POWER0_COM_DOUT | POWER0_DAC_ON |
		   POWER0_COM_OFF | POWER0_VCC5_ON);

	/* GVSS(-8V) ON, VDD ON */
	lcdtg_send(POWERREG1_ADRS,
		   POWER1_VW_OFF | POWER1_GVSS_ON | POWER1_VDD_ON);
	mdelay(2);

	/* COM SIGNAL ON (PICTL[3] = L) */
	lcdtg_send(PICTRL_ADRS, PICTRL_INIT_STATE);

	/* COM ON, DAC ON, VCC5 ON */
	lcdtg_send(POWERREG0_ADRS,
		   POWER0_COM_DCLK | POWER0_COM_DOUT | POWER0_DAC_ON |
		   POWER0_COM_ON | POWER0_VCC5_ON);

	/* VW ON, GVSS ON, VDD ON */
	lcdtg_send(POWERREG1_ADRS,
		   POWER1_VW_ON | POWER1_GVSS_ON | POWER1_VDD_ON);

	/* Signals output enable */
	lcdtg_send(PICTRL_ADRS, 0);

	/* Set Phase Adjust */
	lcdtg_send(PHACTRL_ADRS, get_phadadj());

	/* Initialize for Input Signals from ATI */
	lcdtg_send(POLCTRL_ADRS,
		   POLCTRL_SYNC_POL_RISE | POLCTRL_EN_POL_RISE |
		   POLCTRL_DATA_POL_RISE | POLCTRL_SYNC_ACT_L |
		   POLCTRL_EN_ACT_H);
	udelay(1000);

	/* VGA mode (480x640) */
	lcdtg_send(RESCTL_ADRS, RESCTL_VGA);
}

void lcd_enable(void)
{
    borzoi_panel_power_on();
    enable_backlight();
}
