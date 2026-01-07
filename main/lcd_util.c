/*
 * lcd_util.c
 *
 *  Created on: Jan 5, 2026
 *      Author: alex
 */
#include "freertos/projdefs.h"
#include "sys_includes.h"
#include "driver/i2c_types.h"
#include "sys_types.h"
#include <stdint.h>

#define LCD_SDA_PIN GPIO_NUM_6
#define LCD_SCL_PIN GPIO_NUM_7
//
////esp_lcd_panel_io_i2c_config_t
//
//void lcdInit(void)
//{
//	i2c_master_bus_handle_t i2c_bus = NULL;
//	i2c_master_bus_config_t bus_config = {
//    .clk_source = I2C_CLK_SRC_DEFAULT,
//    .glitch_ignore_cnt = 7,
//    .i2c_port = I2C_NUM_0,
//    .sda_io_num = LCD_SDA_PIN,
//    .scl_io_num = LCD_SCL_PIN,
//    .flags.enable_internal_pullup = true,
//};
//	ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus));
//}

#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>


#include "driver/i2c.h"
#include "driver/i2c_master.h"
#include "driver/i2c_types.h"
#include "esp_sleep.h"


/*!
 *   commands
 */
#define LCD_CLEARDISPLAY 0x01
#define LCD_RETURNHOME 0x02
#define LCD_ENTRYMODESET 0x04
#define LCD_DISPLAYCONTROL 0x08
#define LCD_CURSORSHIFT 0x10
#define LCD_FUNCTIONSET 0x20
#define LCD_SETCGRAMADDR 0x40
#define LCD_SETDDRAMADDR 0x80

/*!
 *   flags for display entry mode
 */
#define LCD_ENTRYRIGHT 0x00
#define LCD_ENTRYLEFT 0x02
#define LCD_ENTRYSHIFTINCREMENT 0x01
#define LCD_ENTRYSHIFTDECREMENT 0x00

/*!
 *   flags for display on/off control
 */
#define LCD_DISPLAYON 0x04
#define LCD_DISPLAYOFF 0x00
#define LCD_CURSORON 0x02
#define LCD_CURSOROFF 0x00
#define LCD_BLINKON 0x01
#define LCD_BLINKOFF 0x00

/*!
 *   flags for display/cursor shift
 */
#define LCD_DISPLAYMOVE 0x08
#define LCD_CURSORMOVE 0x00
#define LCD_MOVERIGHT 0x04
#define LCD_MOVELEFT 0x00

/*!
 *   flags for function set
 */
#define LCD_8BITMODE 0x10
#define LCD_4BITMODE 0x00
#define LCD_2LINE 0x08
#define LCD_1LINE 0x00
#define LCD_5x8DOTS 0x00

typedef struct
{
	i2c_master_bus_config_t bus_cfg;
	i2c_master_bus_handle_t bus_hdl;
	i2c_device_config_t		dev_cfg;
	i2c_master_dev_handle_t  devhdl;
}lcd_ctx_t;

uint8_t bkl_state=0;

typedef union{
	struct
	{
		uint8_t
			RS:1,
			RW:1,
			EN:1,
			BL:1,
			DATA:4;
	};
	uint8_t raw;
}pinmap_t;

lcd_ctx_t lcd;

IRAM_ATTR void lcd_wr(const uint8_t dat, const uint8_t chars)
{
	//tstval = 1^tstval;
	//gpio_set_level(TST_GPIO, tstval);
//	const uint8_t bkl = bkl_state?0x8:0;
//	const uint8_t ctrl = bkl|(chars?0x1:0);
//	const uint8_t enbit = 0x4;
//	const uint8_t dath = ((dat & 0xF0));
//	const uint8_t datl = ((dat << 4) & 0xF0);


	const uint8_t out[4] =
	{
			 (dat & 0xF0) | (bkl_state?0x8:0) |(chars?0x1:0)| 0x4,
			 (dat & 0xF0) | (bkl_state?0x8:0) |(chars?0x1:0),
			 ((dat << 4) & 0xF0) | (bkl_state?0x8:0) |(chars?0x1:0)| 0x4,
			 ((dat << 4) & 0xF0) | (bkl_state?0x8:0) |(chars?0x1:0),
	};
	//printf("data %X, ctrl %X datH %X, datL %X\nb[0]%X b[1]%X b[2]%X b[3]%X\n", dat, ctrl, dath, datl, out[0], out[1], out[2], out[3]);
//	pinmap_t bitz[4];
//	for(int i=0; i< 4; i++)	
//	{
//		bitz[i].raw = out[i];
//		printf("dat[%u] %X : DATA %X, dat %x, en %d, rs %d, bkl %d\n", i,dat, out[i], bitz[i].DATA, bitz[i].EN, bitz[i].RS, bitz[i].BL);
//	}
	ESP_ERROR_CHECK(i2c_master_transmit(lcd.devhdl, &out[0], 4, 5));

}

IRAM_ATTR void lcd_wr_cmd(uint8_t cmd)
{
	lcd_wr(cmd,0);
}
IRAM_ATTR void lcd_wr_dat(uint8_t dat)
{
	lcd_wr(dat, 1);
}

IRAM_ATTR void lcd_gotoline(const uint8_t line, const uint8_t pos)
{
	const uint8_t val = LCD_SETDDRAMADDR | (pos & 0x3f) | (line>0?0x40:0);
	//printf("goto pos %02X\n", val); 
	lcd_wr(val, 0);
}


IRAM_ATTR int lcd_write_str(const char* txt)
{
	if(txt == NULL) return(-1);
	tstval = 1^tstval;
	gpio_set_level(TST_GPIO, tstval);
	
	char* pte = strchr(txt,'\n');
	if(pte == txt) return(0);
	if(pte != NULL) *pte = '\0';
	pte = strchr(txt,'\r');
	if(pte == txt) return(0);
	if(pte != NULL) *pte = '\0';
	int len = strlen(txt);
	len = len>16?16:len;
	int cl = 0;
	int idx = 0;
	uint8_t buf[64];
	const uint8_t ctrl1 = bkl_state?0x9:1;
	const uint8_t ctrl0 = ctrl1 | 0x4;
	
	while((cl < len) && (*txt != '\0'))
	{
		if(idx >= 64)
		{
			printf("ERROR: string %s, len %d, idx %d\n", txt, len, idx);
			break;
		}
		buf[idx++] = ctrl0 |  (txt[cl] & 0xF0);
		buf[idx++] = ctrl1 |  (txt[cl] & 0xF0);
		buf[idx++] = ctrl0 |  ((txt[cl]<<4) & 0xF0);
		buf[idx++] = ctrl1 |  ((txt[cl]<<4) & 0xF0);
		//printf("char %c (%x) pos %d, idx %dn\n%02X | %02X | %02X | %02X \n", txt[cl], txt[cl], cl, idx-4, buf[idx-4], buf[idx-3], buf[idx-2], buf[idx-1]);
		cl++;
		
	}
	ESP_ERROR_CHECK(i2c_master_transmit(lcd.devhdl, buf, idx, 50));
	return(cl);
}

IRAM_ATTR void lcd_clear(void) {lcd_wr(0x01, 0);ets_delay_us(1600);} // return home
IRAM_ATTR void lcd_home(void) {lcd_wr(0x02, 0);ets_delay_us(1600);} // return home

void lcd_init(void)
{
	
	pinmap_t bitz;

	ets_delay_us(600);
	bitz.raw = 0x24;
	printf("init[0.0] DATA %X, dat %x, en %d\n", bitz.raw , bitz.DATA, bitz.EN);

	ESP_ERROR_CHECK(i2c_master_transmit(lcd.devhdl, &bitz.raw, 1, 200));
	ets_delay_us(600);
	bitz.raw = 0x20;
	printf("init[0.1] DATA %X, dat %x, en %d\n", bitz.raw , bitz.DATA, bitz.EN);

	ESP_ERROR_CHECK(i2c_master_transmit(lcd.devhdl, &bitz.raw, 1, 200));
	ets_delay_us(1000);
}


const uint8_t FuncSet = LCD_FUNCTIONSET | LCD_2LINE | LCD_5x8DOTS ;
const uint8_t DispCtrl = LCD_DISPLAYCONTROL | LCD_DISPLAYON | LCD_BLINKOFF;
const uint8_t EntryMode = LCD_ENTRYMODESET | LCD_ENTRYLEFT;


void lcdInit(void)
{
	lcd.bus_cfg.flags.enable_internal_pullup = 0;
	lcd.bus_cfg.clk_source= I2C_CLK_SRC_DEFAULT;
    lcd.bus_cfg.scl_io_num = LCD_SCL_PIN;
    lcd.bus_cfg.sda_io_num = LCD_SDA_PIN;
    lcd.bus_cfg.glitch_ignore_cnt = 7;
    lcd.bus_cfg.trans_queue_depth = 0;
    lcd.bus_cfg.i2c_port = -1;
    lcd.bus_cfg.intr_priority = 0;


	lcd.dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
	lcd.dev_cfg.device_address = 0x27;//0x08;
	lcd.dev_cfg.scl_speed_hz = 100000;
	lcd.dev_cfg.flags.disable_ack_check = 0;
	lcd.dev_cfg.scl_wait_us = 0;//20000;
	
	printf("Start LCD init...\n");
	bkl_state = 0;
	ESP_ERROR_CHECK(i2c_new_master_bus(&lcd.bus_cfg, &lcd.bus_hdl));
	ESP_ERROR_CHECK(i2c_master_bus_add_device(lcd.bus_hdl, &lcd.dev_cfg, &lcd.devhdl));
	const uint8_t zero = 0;
	ESP_ERROR_CHECK(i2c_master_transmit(lcd.devhdl, &zero, 1, 200));
	vTaskDelay(pdMS_TO_TICKS(1000));

	lcd_init();
	vTaskDelay(pdMS_TO_TICKS(10));
	lcd_wr_cmd(FuncSet);
	ets_delay_us(1000);
	lcd_wr_cmd(DispCtrl);
	ets_delay_us(200);
	lcd_wr_cmd(EntryMode);
	ets_delay_us(200);
	lcd_wr_cmd(0x01); // clr display + ON BACKLIGHT
	ets_delay_us(2000);
	lcd_wr_cmd(0x02); // return home
	bkl_state = 1;
	printf("DONE LCD init...\n");
	vTaskDelay(pdMS_TO_TICKS(500));	
}
