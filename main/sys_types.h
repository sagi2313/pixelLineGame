/*
 * sys_types.h
 *
 *  Created on: Dec 26, 2024
 *      Author: alex
 */

#ifndef SYS_TYPES_H_
#define SYS_TYPES_H_

#include <stdint.h>

#include "spinlock.h"
#include "sys_includes.h"
#include "gameTypes.h"
//#define ESP_EVB 
//#define ESP_POE2
#define ESP_GATEWAY
//#define ESP_POE

//#define PANEL_RGB

#define TX_RATEID_DEF 2

#define DMX_RMT_RESOL_HZ 4000000lu

// 50 nSec resolution
#define NRZ_RMT_RESOL_HZ 20000000lu

#define TICK_DIV 1000000llu

#define _2us ((2u * DMX_RMT_RESOL_HZ) / TICK_DIV)
#define _4us ((4u * DMX_RMT_RESOL_HZ) / TICK_DIV)

#define _Xus(x) (((unsigned long)x * DMX_RMT_RESOL_HZ) / TICK_DIV)

#define _Xns(x) (((unsigned long)x * (NRZ_RMT_RESOL_HZ /1000lu )) / TICK_DIV)

#define REFRESH_TICKS(T) ( (T < 1)?100:( (T>1000)?1:(1000/T) ) ) 

#define CHANNELS 		(1u)
#define CHANBITS 		((uint32_t)((BIT(CHANNELS)) -1u) )

#define DMX_BUF_CNT	  	(4u)
#define LDATA_BUF_CNT 	((DMX_BUF_CNT) * (CHANNELS) )

#if (((LDATA_BUF_CNT) & (LDATA_BUF_CNT - 1)) || (LDATA_BUF_CNT < 4) || (LDATA_BUF_CNT > 128)) 
#error LDATA_BUF_CNT has to be a power of 2, > 2 and up to 128
#endif


#define BOARD_RMT_GPIO GPIO_NUM_20
#define TST_GPIO GPIO_NUM_19
#define OUTS_BITMASK ((uint64_t) ((1ull << BOARD_RMT_GPIO) | ((uint64_t)(1ull << TST_GPIO))) )

#define BTN_IN_RED GPIO_NUM_21
#define BTN_IN_GRN GPIO_NUM_22
#define BTN_IN_BLU GPIO_NUM_23
#define BTN_IN_FIRE GPIO_NUM_5
#define BTNS_BITMASK ((uint64_t)((1ull << BTN_IN_RED) | (1ull << BTN_IN_GRN) |(1ull << BTN_IN_BLU) |(1ull << BTN_IN_FIRE)))

#define MKENUM(N, M) \
	extern const char* const N##_name[]; \
	typedef enum { M  max_##N }N##_e;


#define TESTENU \
ENU(NONE, 0) \
ENU(ALEX, 0x80) \
ENU(SAGI, 0x08)

#define ENU(x,y) x = y,
typedef enum { TESTENU }test_e;
#undef ENU

#define ENU(x,y) y+
static const uint32_t ALLOR = TESTENU 0;
#undef ENU

#define STRFY(V) #V
#define ENU(x,y) case y: return(STRFY(x));

#define TTTOSTR(S) \
switch(S) \
{\
TESTENU \
default: return("NONE");\
} 

static inline const char* testtostr(uint32_t x) { TTTOSTR((uint32_t)x) }
#undef ENU
#undef STRFY
#define CFG_KWS \
	ENU(nodename, char*, NodeName, Name of node which also appears in artnet poll) \
	ENU(eth_ip, esp_ip4_addr_t, ,) \
	ENU(eth_msk, esp_ip4_addr_t, ,) \
	ENU(wifi_ip,esp_ip4_addr_t, ,) \
	ENU(wifi_msk, esp_ip4_addr_t, , ) \
	ENU(acn_uni, uint16_t, , ) \
	ENU(art_net, uint8_t, , ) \
	ENU(art_sub, uint8_t, , ) \
	ENU(art_uni, uint8_t, , ) \
	ENU(sdpolicy,uint8_t, , ) \
	ENU(sigpolicy_all, uint8_t, , ) \
	ENU(wifi_fb, uint8_t, , ) \
	ENU(sl_cfg, uint8_t, , ) \
	ENU(dl_cfg, uint8_t, , ) \
	ENU(websrv_close, uint32_t, , )\
	ENU(ap_name, char*, , ) \
	ENU(ap_pwd, char*, , ) \
	ENU(reboot, uint8_t, , ) \
	ENU(factory_def, uint8_t, , ) \
	ENU(txrate, uint8_t, , )  \
	ENU(followtx, uint8_t, , )  \
	ENU(conttx, uint8_t, , )  \
	ENU(isnrz, uint8_t, , )  \
	ENU(ishtp, uint8_t, , )  \
	ENU(gmaster, uint8_t, , )  \
	ENU(proto, uint8_t, , )  \
	ENU(ignoresync, uint8_t, ,) \
	ENU(dhcp, uint8_t, ,) \
	ENU(section, uint8_t, ,) \
	
#define ENU(x,y, ...) x##_e,

MKENUM(kw_cfg, CFG_KWS)
#undef ENU

typedef uint32_t color_t;
//typedef struct __board_t *board_t;
#pragma pack(1)
typedef union
{
	struct
	{
		uint8_t red;
		uint8_t grn;
		uint8_t blu;
		//uint8_t brt;
	};
	//uint32_t	raw;
	uint8_t		bytes[3];
}pixel_t;
#pragma pack()
typedef  struct
{
	char*		name;
	color_t		color;
	uint8_t		bits;
}gameColor_t;

typedef struct
{
	uint8_t  colIdx;
	uint8_t	 idx;
	uint16_t spd;
}particle_t;

typedef struct
{
	uint8_t		line_lenght;
	uint8_t		draw_lenght;
	uint8_t		snake_length;
	uint8_t		tip_idx;
	union{
		uint8_t* raw_pix;
		pixel_t* pixels;
		};
}board_t;

typedef struct
{
	char*		name;
	uint8_t		gameOver;
	uint8_t		lives;
	uint8_t		gun_col;
	particle_t	bullet;
	uint8_t		succ_cnt;
	uint16_t	speed;
	uint16_t	nextParticle;
	uint16_t	score;
}player_t;

#define lineLength 49


extern const color_t RED; 
extern const color_t GRN;
extern const color_t ORN;
extern const color_t BLU;
extern const color_t MOV;
extern const color_t MAG;
extern const color_t BLK;
extern const color_t WHITE;

typedef enum
{
	stat_undef = 0,
	stat_sys_ok = 1,
	stat_eth_dn = 2,
	stat_no_ip = 4,
	stat_no_ldata = 8,
	stat_intern_err = 0x1000,
	stat_rq_full_err = 0x1001,
	stat_rmt_out_err = 0x1002,
	stat_eth_err = 0x1004,
	stat_malloc_fail_err = 0x1008,
	stat_frq_lock_err = 0x1010,
	stat_rq_lock_err = 0x1011,
	stat_all_err = 0xffff
}gstat_e;

typedef enum
{
	proto_undef = 0,
	proto_artnet = 1,
	proto_sacn = 2,
	proto_max
}in_proto_e;

typedef enum
{
	typ_undef_e,
	typ_values_e,
	typ_sync_e
}rq_msg_typ_e;

typedef enum{
	ind_pol_def,
	ind_pol_disc,
	ind_pol_off,
	ind_pol_max
}indic_policy_e;

typedef enum
{
	play_undef = 0,
	play_own_tick_only = 1,
	play_own_tick = 2,
	play_only_art = 4,
	play_art_tick = 8
}play_mode_e;

typedef struct
{
	union
	{
		uint8_t cols[3];
		struct
		{
			uint8_t g,r,b;
		};
		color_t	col;
	};
	uint16_t flash_per;
	uint16_t flash_dur;
	uint16_t flash_now;
	uint8_t *vout;
	uint8_t inten:7, on:1;
}pled_t;

typedef struct
{
	rmt_channel_handle_t	rmtChanHan;
	rmt_encoder_handle_t	rmtEncoderHan;
	rmt_tx_channel_config_t rmtChanCfg;
	rmt_transmit_config_t	tx_cfg;

	union
	{
		struct
		{
			pled_t	out_leds[CHANNELS];
			pled_t	art_led;
		};
		pled_t leds_arr[1+CHANNELS];
	};
	uint8_t pouts[3 * (CHANNELS + 1)];
	uint8_t override:1, dc:7;
	TickType_t keep_over;
	uint8_t g_inten:7, g_on:1;
	uint16_t blink_period;
	uint16_t blink_dur;
}panel_leds_t;

typedef struct
{
	uint32_t	online_bm;
	uint32_t	updated_bm;
	uint32_t	err;
	uint32_t	ppQ_err[CHANNELS];
}out_stat_t;


typedef enum 
{
	send_nrz_rst,
	send_nrz_data,
}nrz_enc_states_e;

typedef struct 
{
	uint8_t chan_id;
	uint8_t  bitIdx;
	uint8_t  *data_in;
	uint16_t len;
	uint16_t offset;	
	nrz_enc_states_e state;
	size_t tot_writen;
	uint32_t	session;
	uint32_t 	start_ts;
}nrz_encoder_t;

typedef struct
{
	uint8_t					ch_id;
	uint8_t					isNrz:1, init:1, nc:6;
	rmt_channel_handle_t	rmtChanHan;
	rmt_encoder_handle_t	rmtEncoderHan;
	rmt_tx_channel_config_t rmtChanCfg;
	rmt_transmit_config_t	tx_cfg;
}chan_out_cfg_t;

#define NVSMAGIC  0xBEEFCAFE


#define     PL_UP_FLAG				(BIT(CHANNELS) - 1u)
//#define		SYS_RDY_FLAG			BIT(CHANNELS)
#define		OUT_CFG_UPD				BIT(CHANNELS + 1)
#define		CONS_RDY_FLAG			BIT(CHANNELS + 2)
#define		FLAG_CFG_CHANGE			BIT(CHANNELS + 3)
#define		FLAG_NODE_REBOOT_RQ		BIT(CHANNELS + 4)
//#define		HAVE_HOST_CFG			BIT(CHANNELS + 5)
#define		FLAG_SOCK_STOPPED		BIT(CHANNELS + 6)
#define		FLAG_SOCK_UP			BIT(CHANNELS + 7)
#define		FLAG_STOP_PROD			BIT(CHANNELS + 8)
#define		FLAG_DATA_UP			BIT(CHANNELS + 9)
#define		ETH_RDY_FLAG			BIT(CHANNELS + 10)
#define		HAVE_IP_FLAG			BIT(CHANNELS + 11)
//	#define		HTTP_CLIENT_FLAG		BIT(CHANNELS + 12)
//	#define     FLAG_WEBSRV_UP			BIT(CHANNELS + 13)
#define		FLAG_NODE_STATUS_CLNT	BIT(CHANNELS + 14)
#define		FLAG_ART_STATS_RDY		BIT(CHANNELS + 15)
#define		ETH_INIT_FLAG			BIT(CHANNELS + 16)
#define		FLAG_WIFI_INIT			BIT(CHANNELS + 17)
#define		FLAG_WIFI_CONN			BIT(CHANNELS + 18)
#define		ETH_RDY  (ETH_INIT_FLAG | HAVE_IP_FLAG | ETH_RDY_FLAG)


ESP_EVENT_DECLARE_BASE(SYS_EVENT);


#define NET_TAG		"NET"
#define ART_TAG		"ART"
#define WEB_TAG 	"WEB"
#define SYS_TAG 	"SYS"
#define ETH_TAG 	"ETH"
#define RMT_TAG		"RMT"
#define SACN_TAG	"ACN"
#define WIFI_TAG	"WIFI"
#define EVT_TAG		"EVT"
#define ACL 		"ACN_LIST"
#define WSF_TAG		"WSF"


typedef struct
{
	board_t		   board;
	player_t	   player;
	chan_out_cfg_t chans[CHANNELS];
}sys_t;

extern uint8_t tstval;
extern sys_t* sys;

#endif /* SYS_TYPES_H_ */
