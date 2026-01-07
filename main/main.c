#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_log_timestamp.h"
#include "freertos/projdefs.h"
#include "gameTypes.h"
#include "hal/gpio_types.h"
#include "sys_includes.h"
#include "sys_types.h"
#include <stdint.h>
#include "bootloader_random.h"
sys_t app;
sys_t* sys = &app;

#define GPIO_OUTPUT_PIN_SEL  ((1ULL<< BOARD_RMT_GPIO) | (1ULL<< GPIO_NUM_6 ) | (1ULL<< GPIO_NUM_7))

#define REDV(R) (((uint32_t)R) << 8u)
#define GRNV(G) ((uint32_t)G) 
#define BLUV(B) (((uint32_t)B)<<16u)

extern void lcdInit(void);
uint8_t tstval=0;
const color_t RED = REDV(0xFF); 
const color_t GRN = GRNV(0xFF);
const color_t ORN = REDV(0xFF)|GRNV(0x60);
const color_t MOV = BLUV(0xFF)|REDV(0x50);
const color_t MAG = BLUV(0xAF)|REDV(0x80);
const color_t BLU = BLUV(0xFF);
const color_t CYAN = (GRN | BLUV(0xFF));
const color_t BLK = 0;
const color_t WHITE = 0xFFFFFF;

const gameColor_t gameCols[8] =
{
	{.name = "OFF", .color = BLK, .bits = 0},
	{.name = "RED", .color = RED, .bits = 1},
	{.name = "GRN", .color = GRN, .bits = 2},
	{.name = "ORN", .color = ORN, .bits = 3},
	{.name = "BLU", .color = BLU, .bits = 4},
	{.name = "MAG", .color = MAG, .bits = 5},
	{.name = "CYAN", .color = CYAN, .bits = 6},
	{.name = "WHT", .color = WHITE, .bits = 7} 
};

const gpio_num_t btns_gpios[4] ={BTN_IN_RED, BTN_IN_GRN, BTN_IN_BLU, BTN_IN_FIRE};
const char* names[4] = {"RED", "GRN", "BLU", "HIT"};
#define BTN_HYST 500
extern uint32_t esp_log_early_timestamp(void);
typedef struct
{
	gpio_num_t num;
	uint32_t  	cnt:20,
				last_lvl:1,
				now_lvl:1,
				upd:1;
}btn_t;

btn_t btns[4];

static void IRAM_ATTR gpio_isr_handler(void* arg)
{
	//if((sys) && sys->evt_queue)	xQueueSendFromISR(sys->evt_queue, &pir_msg, NULL);
	//gpio_set_level(CONFIG_STATUS_LIGHT,  gpio_get_level(CONFIG_PIR_SENSOR_IN));
	const int num = ((int)arg);
	btn_t* btn = &btns[num];
	const int val = gpio_get_level(btn->num);
	
	//ESP_EARLY_LOGI("BTN","\t\t %s(%u): %d ",names[num], btn->num, val);
	if(btn->now_lvl == val)
	{
		//ESP_EARLY_LOGI("BTN","\t\t %s: SAME?? ",names[num]);
		return;
	}
	if(btn->last_lvl != val)
	{
		btn->cnt = 0;
		btn->last_lvl = val;
		return;
	}
	if(btn->cnt >= BTN_HYST)
	{
		btn->now_lvl = val;
		//ESP_EARLY_LOGI("BTN","UPDATED  %s(%u): %d",names[num], btn->num, val);
		gpio_set_intr_type(btn->num, val?GPIO_INTR_LOW_LEVEL:GPIO_INTR_HIGH_LEVEL);
		btn->upd = 1;
		return;
	}
	btn->cnt++;
}

void config_pins(void)
{
	memset((void*)(&btns[0]), 0, (4 * sizeof(btn_t)));
	gpio_config_t io_conf = {};
	 //interrupt of rising edge
    io_conf.intr_type = GPIO_INTR_LOW_LEVEL;
    //bit mask of the pins, use GPIO4/5 here
    io_conf.pin_bit_mask = BTNS_BITMASK;
    //set as input mode
    io_conf.mode = GPIO_MODE_INPUT;
    //enable pull-up mode
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 1;
    gpio_config(&io_conf);
    //install gpio isr service
    gpio_install_isr_service(0);
    //hook isr handler for specific gpio pin

        //disable interrupt
    io_conf.intr_type = GPIO_INTR_DISABLE;
    //set as output mode
    io_conf.mode = GPIO_MODE_OUTPUT;
    //bit mask of the pins that you want to set,e.g.GPIO18/19
    io_conf.pin_bit_mask = OUTS_BITMASK;
    //disable pull-down mode
    io_conf.pull_down_en = 0;
    //disable pull-up mode
    io_conf.pull_up_en = 0;
    //configure GPIO with the given settings
    gpio_config(&io_conf);
	gpio_set_level(TST_GPIO, 0);
    for(int i =0; i < 4; i++)
    {
		btns[i].num = btns_gpios[i];
		btns[i].now_lvl = gpio_get_level(btns_gpios[i]);
		gpio_isr_handler_add(btns_gpios[i], gpio_isr_handler, (void*)i/*void*)&btns_gpios[i]*/);
	}	
}


void initPlayer(void)
{
	memset((void*)sys, 0, sizeof(sys_t));
	sys->board.pixels = malloc((lineLength + 1) * sizeof(pixel_t));
	printf("Allocated memory for board at %p: line length %u (sizeof %u)\n", sys->board.pixels, (lineLength + 1) * sizeof(pixel_t), sizeof(pixel_t));
	if(sys->board.pixels) memset(sys->board.pixels, 0, (lineLength + 1) * sizeof(pixel_t));
	else return;
	sys->board.line_lenght = lineLength;
	for(int j=0; j < CHANNELS; j++)	sys->chans[j].isNrz = 1;
	config_pins();
	rmt_sys_ini();
	sys->board.tip_idx = lineLength - 1;
	sys->player.gun_col = 0;
	sys->player.lives = 5;
	sys->player.speed = 5000;
	sys->player.gameOver = 0;
}

color_t getRandomColor(void)
{
	return(gameCols[1 +(7 & esp_random())].color);
}

uint16_t getSpeed(void)
{
	uint16_t spd;
	if(sys->player.score < 500) spd = 5000 - 100 * (sys->player.score/10);
	else spd = 100;
	return(spd);
}

extern void lcd_write_str(char* txt);
extern void lcd_wr_dat(uint8_t dat);
extern void lcd_clear(void);
extern void lcd_home(void);
extern void lcd_gotoline(const uint8_t line, const uint8_t pos);


void procBoard(void)
{
	//do gun tip;
	sys->board.raw_pix[1] = (sys->player.gun_col & 1)?0x28:0;
	sys->board.raw_pix[0] = (sys->player.gun_col & 2)?0x18:0;
	sys->board.raw_pix[2] = (sys->player.gun_col & 4)?0x28:0;
	sys->board.draw_lenght = 1;
	if(sys->player.bullet.idx >= sys->board.line_lenght)
	{
		sys->player.bullet.idx = 0;
		sys->player.bullet.colIdx = 0;
	}
	else
	{	
		if(sys->player.bullet.idx > 0)
		{
			int idx = sys->player.bullet.idx * 3;
			
			sys->board.raw_pix[idx + 1] = 0;
			sys->board.raw_pix[idx + 0] = 0;
			sys->board.raw_pix[idx + 2] = 0;
			idx +=3;
			sys->board.raw_pix[idx + 1] = (sys->player.bullet.colIdx & 1)?0x28:0;
			sys->board.raw_pix[idx + 0] = (sys->player.bullet.colIdx & 2)?0x18:0;
			sys->board.raw_pix[idx + 2] = (sys->player.bullet.colIdx & 4)?0x28:0;
			sys->player.bullet.idx++;
			sys->board.draw_lenght += sys->player.bullet.idx ;
		}
	}
	//printf("BULLET__PROC: idx %u,\n", sys->player.bullet.idx);
}

void app_main(void)
{
	vTaskDelay(pdMS_TO_TICKS(100));
	ESP_LOGI("APP","Starting app, init RMTs");
	initPlayer();
	bootloader_random_enable();

	particle_t part;
	part.colIdx =  (esp_random() % 7) + 1;
	vTaskDelay(pdMS_TO_TICKS(1000));
	lcdInit();
	printf("starting MAIN\n");

	char txt[2][20];
	char refresh = 1;
	//uint32_t loop = 0;

    while (true)
    {
		
		//printf("MAIN %c  : loop %lu\n",part.colIdx , ++loop);

        vTaskDelay(pdMS_TO_TICKS(10));
        if(sys->player.gameOver > 0)
        {
			if(sys->player.gameOver == 1) refresh = 1;
			sys->player.gameOver--;
			continue;
		}
        for(int i=0; i < 4; i++)
        {
			if(btns[i].upd)
			{
				btns[i].upd = 0;
				if(btns[i].now_lvl)
				{
					if(i < 3)
					{
						sys->player.gun_col ^= (1<<i);						
						//printf("gun : %s\n", gameCols[sys->player.gun_col & 7].name);
						refresh |= 3;

					}
					else
					{
						if(sys->player.gun_col!= part.colIdx)
						{
							if(sys->player.lives > 0)
							{
								sys->player.lives--;
								//printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>Lives %u\n", sys->player.lives);
								refresh |= 1;
							}
							else
							{
								//printf("+++++++++++++++++++++++++++++++++++GAME__OVER\n");
								sys->player.gameOver = 250;
								sys->player.lives = 5;
								refresh |= 1;
							}
							if(sys->player.succ_cnt>0) sys->player.succ_cnt--;
						}
						else
						{
							//printf("----------------------------------- hits %u!!\n", sys->player.score);
							++sys->player.score;
							if(sys->player.succ_cnt < 10)
							{
								sys->player.succ_cnt++;
							}
							else
							{
								sys->player.succ_cnt = 0;
								if(sys->player.lives < 5)
								{
									sys->player.lives++;
									//printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>SCORE %u\n", sys->player.lives);
									refresh=1;
								}
							}
						}
						sys->player.bullet.colIdx = sys->player.gun_col;
						sys->player.bullet.idx = 1;
						sys->player.bullet.spd = 10;
						sys->player.gun_col = 0;
						part.colIdx =  (esp_random() % 7) + 1;
						//printf("gun : FIRE!\nNew Color is %s\n", gameCols[part.colIdx ].name);
						refresh |= 3;
					}
				}
			}
		}
		if(sys->player.bullet.idx > 0)
		{
//			if(sys->player.bullet.spd > 1)
//			{
				refresh |= 2;
//				sys->player.bullet.spd = 0;
//			}
//			else
//			{
//				sys->player.bullet.spd++;
//			}
			//printf("BULLET: idx %u, spd %u, col %u\n", sys->player.bullet.idx , sys->player.bullet.spd, sys->player.bullet.colIdx);
		}
		if(refresh & 1)
		{
			//lcd_clear();
			//lcd_home();
			if(sys->player.gameOver)
			{
				lcd_clear();
				lcd_write_str("   GAME  OVER   ");
			}
			else
			{
				sprintf(txt[0], "hit %2u next %4s", sys->player.score, gameCols[part.colIdx ].name);
		        sprintf(txt[1], "life %u gun  %4s", (sys->player.lives & 7), gameCols[sys->player.gun_col & 7].name );
		        //const uint32_t ts = esp_log_timestamp();
		        lcd_gotoline(0,0);
		        lcd_write_str(txt[0]);
		        lcd_gotoline(1,0);
		        lcd_write_str(txt[1]);
//		        const uint32_t ts2 = esp_log_timestamp();
//		        printf("lcd time %lu\n", ts2 - ts);
		    }
		 }
		 if(refresh & 2)
		 {

			procBoard();
			doSendData();

		}
        refresh = 0;
    }
}
