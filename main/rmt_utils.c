/*
 * rmt_utils.c
 *
 *  Created on: Dec 21, 2024
 *      Author: alex
 */


/*
 * rmt_util.c
 *
 *  Created on: Dec 8, 2024
 *      Author: alex
 */


#include "driver/rmt_common.h"
#include "driver/rmt_tx.h"
#include "esp_err.h"
#include "esp_log.h"
//#include "freertos/projdefs.h"

#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include "portmacro.h"
#include "soc/gpio_num.h"
#include "spinlock.h"
#include "sys_types.h"
#include "sys_includes.h"

#include <stdbool.h>
#include <stdint.h>

IRAM_ATTR const rmt_symbol_word_t nrz_start =
{
	{.duration0 = (_Xns(3200)), .duration1 = (_Xns(3200)), .level0 = 0, .level1 = 0}  
};

IRAM_ATTR const rmt_symbol_word_t rmt_map_nrz[2] =
{
	{ .duration0 = (_Xns(350)), .duration1 = (_Xns(850)), .level0 = 1, .level1 = 0},
	{ .duration0 = (_Xns(850)), .duration1 = (_Xns(350)), .level0 = 1, .level1 = 0},
};

const gpio_num_t dmx_pinz[CHANNELS] = {BOARD_RMT_GPIO /*, GPIO_NUM_5*/};


#if USE_RMT_CB
bool IRAM_ATTR rmt_txdone_cb(rmt_channel_handle_t chan, const rmt_tx_done_event_data_t* ev, void* usr)
{	
	const uint8_t this_id = ((chan_out_cfg_t*)usr)->ch_id;
	//const uint8_t id = this_id->ch_id;
	BaseType_t woken = 0;

	xTaskNotifyFromISR(sys->pl[this_id].tsk_handle, (uint32_t)tx_done_e, eSetBits, &woken);
	//ets_printf("rmt done woken %u, han %lu, chan %u\n",woken,sys->player_task_han, this_id->ch_id);
	return( (woken > 0) );
}

const IRAM_ATTR rmt_tx_event_callbacks_t rmt_cb = {.on_trans_done = rmt_txdone_cb};
#endif
//static const portMUX_TYPE lock_ini = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE loglok = portMUX_INITIALIZER_UNLOCKED;

portMUX_TYPE rmt_lock = portMUX_INITIALIZER_UNLOCKED;

static size_t IRAM_ATTR nrz_encoder_callback(const void *data, size_t data_size,
                               size_t symbols_written, size_t symbols_free,
                               rmt_symbol_word_t *symbols, bool *done, void *arg)
{
    // We need a minimum of 5 symbol spaces to encode a byte. We only
    // need one to encode a reset, but it's simpler to simply demand that
    // there are 5 symbol spaces free to write anything.
    nrz_encoder_t* encnrz = (nrz_encoder_t*)arg;
    if((encnrz->chan_id >= CHANNELS) && (encnrz->chan_id  != 0xff))
    {
		ESP_LOGE(RMT_TAG, "invalid channel %u\n", encnrz->chan_id );
		return(0);
	}
	

    //if(encnrz->chan_id < 1)ets_printf("%s : ENTERING state %u, sym_written %u, sym_free %u, offs %u, datasiz %u, datapt %p\n",        __FUNCTION__,  (uint32_t)encnrz->state, symbols_written, symbols_free, encnrz->offset, data_size, data);
	
	uint32_t now = esp_log_timestamp();
	size_t symbol_pos = 0;
	switch(encnrz->state)
	{
		case send_nrz_rst:
		{		
			*done = false;
//			TaskStatus_t pxTaskStatus;
//			vTaskGetInfo(NULL, &pxTaskStatus,pdFALSE,eRunning); 
          	encnrz->session++;
          	encnrz->start_ts = now;
//			if (encnrz->chan_id  != 0xff)
//			{
//				portENTER_CRITICAL_ISR(&rmt_lock);
//				ESP_EARLY_LOGI(__func__, "============ START(%4lu) v0 %u Core %d chan %u len %u", encnrz->session, *(uint8_t*)data, xPortGetCoreID(), encnrz->chan_id, (uint16_t)data_size);
//				portEXIT_CRITICAL_ISR(&rmt_lock);
//			} 
			if(symbols_free < 8)
			{
				//ets_printf("%s : ID %u: sym_free %u\n",  __FUNCTION__, encdmx->chan_id, symbols_free);
				ets_printf("ON FRESH ... free %u\n", symbols_free);
				return(0);
			}
			for(int j=0;j<8;j++)symbols[j] = nrz_start;
			symbol_pos = 8;
			symbols_free -=8;
			encnrz->tot_writen = 0; // set 0, since these 2 symbols will be added from symbol_pos
			encnrz->state = send_nrz_data;
			encnrz->offset = 0;
			encnrz->len = data_size;
			encnrz->bitIdx = 7;
			if(symbols_free < 1)
			{
				ets_printf("%lu: starting NRZ, symbols_free %u bytes\n", now, symbols_free);
				encnrz->tot_writen = 8;				
				return(8);
			}
			//if(encnrz->chan_id < 1) ets_printf("%lu: starting NRZ, %u bytes\n", now, data_size);
			//FALLTHROUGH
		}
		case send_nrz_data:
		{
			*done = false;
			const uint8_t* ptr = (uint8_t*)data;
			uint8_t byte = ptr[encnrz->offset];
			//if((encnrz->chan_id < 1) && (encnrz->bitIdx < 1)) ets_printf("%lu: WTF, SF %u\n", now, symbols_free);
			//if((encnrz->chan_id < 1) && (encnrz->offset >= encnrz->len)) ets_printf("%lu: WTF2, SF %u\n", now, symbols_free);
			if( encnrz->bitIdx < 7)
			{				
				byte <<= ( 7 - (encnrz->bitIdx));
			}
			
			//ets_printf("starting, free %u,  byte %X shifted at %u, gives %X\n", symbols_free, ptr[encdmx->offset], encdmx->bitIdx, byte);
			while(symbols_free > 0)
			{
				symbols_free--;
				//ets_printf("WHILE: ID symFree %u offs %u, bitIdx %u \n", symbols_free, encdmx->offset, encdmx->bitIdx);
				//if(encnrz->chan_id < 1)ets_printf("%lu: cont NRZ, bitIdx %u, SF %u\n", now, encnrz->bitIdx, symbols_free);
				symbols[symbol_pos++] = rmt_map_nrz[(byte & 0x80) > 0?1:0];

				//ets_printf("byte %X shifted at %u, gives %X \n", ptr[encdmx->offset], encdmx->bitIdx, byte);				
				
				if(encnrz->bitIdx < 1)
				{
					if(++encnrz->offset >= encnrz->len)
					{
//						if(encnrz->chan_id < 0xff)
//						{
//							portENTER_CRITICAL_ISR(&rmt_lock);
//							ESP_EARLY_LOGI(__func__, "************  DONE(%4lu)  Core %d chan %u SF %u SP %u TW %u dur %lu", encnrz->session, xPortGetCoreID(),encnrz->chan_id, symbols_free, symbol_pos, (symbol_pos+ encnrz->tot_writen),(now - encnrz->start_ts));
//							portEXIT_CRITICAL_ISR(&rmt_lock);
//						}
						*done = true;
						encnrz->state = send_nrz_rst;
						return(symbol_pos);
						break;
					}
					byte = ptr[encnrz->offset];
					encnrz->bitIdx = 7;
				}
				else
				{
					encnrz->bitIdx--;
					byte <<= 1;
				}	
			}
			encnrz->tot_writen += symbol_pos;
			//ets_printf("starting byte %X shifted at %u, gives %X, RETURN %u\n",  ptr[encdmx->offset], encdmx->bitIdx, byte, symbol_pos);
			return(symbol_pos);
		}
		default:
		{
			ESP_LOGE(__FUNCTION__,"ERROR State %u\n", encnrz->state);
			encnrz->state = send_nrz_rst;
			*done = true;
			return(0);
		}
	}
}

esp_err_t rmt_new_nrz_encoder(rmt_encoder_handle_t *ret_encoder, uint8_t id)
{
	rmt_encoder_handle_t simple_encoder = NULL;
	nrz_encoder_t *nrz_enc = rmt_alloc_encoder_mem(sizeof(nrz_encoder_t));
	rmt_simple_encoder_config_t simple_encoder_cfg = {
    .callback = nrz_encoder_callback,
    .arg = (void*)nrz_enc,
    .min_chunk_size = 64
	};
	memset((void*)nrz_enc, 0, sizeof(nrz_encoder_t));
	nrz_enc->chan_id = id;
	
	ESP_LOGI(RMT_TAG, "%s : Created new NRZ encoder at %p, id %u\n", __FUNCTION__, nrz_enc, nrz_enc->chan_id);
	ESP_ERROR_CHECK(rmt_new_simple_encoder(&simple_encoder_cfg, &simple_encoder));
	*ret_encoder = simple_encoder;
	return(ESP_OK);
}
//
//
//void refTick( TimerHandle_t xTimer )
//{
//	const player_t* pl = (player_t*)pvTimerGetTimerID( xTimer );
////	static uint32_t oltd = 0;
////	const uint32_t now = esp_log_timestamp();
////	ets_printf("Tick %lu, %lu\n", now, now - oltd);
////	oltd = now;
//
//	BaseType_t woken = 0;
//	xTaskNotifyFromISR(pl->tsk_handle, (uint32_t)tmr_tick_notfy, eSetBits, &woken);
//	portYIELD_FROM_ISR( woken );
//}
//
//static void updatePeriod(player_t* pl)
//{
//	static int8_t old_period_idx = -1;
//	if(pl->refTmr == NULL)
//	{
//		pl->refPeriod = (1000u / (uint32_t)txrates[ sys->devcfg.txrate_idx ]);
//		pl->refTmr = xTimerCreate( "RefTmr", pdMS_TO_TICKS(pl->refPeriod), pdTRUE, (void*)pl, refTick);
//		ESP_LOGI(pl->tskName,"%lu: Starting Timer[%u] First time", esp_log_timestamp(), pl->ctx.myId);			
//	}
//	if(old_period_idx != sys->devcfg.txrate_idx )
//	{
//		pl->refPeriod = (1000u / (uint32_t)txrates[ sys->devcfg.txrate_idx ]);
//		if(pl->refPeriod < txrates[0]) pl->refPeriod = txrates[TX_RATEID_DEF];
//		xTimerChangePeriod(pl->refTmr, pdMS_TO_TICKS(pl->refPeriod), portMAX_DELAY);
//		xTimerStop(pl->refTmr, portMAX_DELAY);	
//		ESP_LOGI(pl->tskName, "Period[%u] set to %lu mSec : %u Hz (idx %u)",  pl->ctx.myId, pl->refPeriod, txrates[ sys->devcfg.txrate_idx ], sys->devcfg.txrate_idx);
//		old_period_idx = sys->devcfg.txrate_idx; 			
//	}
//	xTimerStart(pl->refTmr, portMAX_DELAY);
//}

esp_err_t doSendData(void)
{
	const chan_out_cfg_t* cfg = &sys->chans[0];
	esp_err_t err = ESP_OK;
	const size_t len = 3 * (size_t)sys->board.draw_lenght;
//	const dmx_buff_t* dbuf = &pl->dmx_qs.dat[pl->dmx_qs.rd_curr];
//	buff = &dbuf->data[0];
//	len = dbuf->len;
	//printf("ENTER %s, data len %u\n", __FUNCTION__, sys->board.draw_lenght);
	err = rmt_transmit(cfg[0].rmtChanHan,cfg[0].rmtEncoderHan, sys->board.raw_pix, len, &cfg[0].tx_cfg);
//
	if(err != ESP_OK)
	{
		ESP_LOGE("RMT_SEND", "rmt_transmit returns(%d) %s : len %u", err, esp_err_to_name(err), sys->board.draw_lenght);
	}
	else
	{
		#if USE_RMT_CB
		ulTaskNotifyValueClear(NULL, tx_done_e );
		#endif
	}	
	return(err);
}


void rmt_sys_ini(void)
{
	ESP_LOGI(RMT_TAG,"Entered %s", __FUNCTION__);
	chan_out_cfg_t* cfg;
	esp_err_t ret;
	bool isNrz;
	for(int i = 0; i < CHANNELS; i++)
	{
		cfg = &sys->chans[i];
		if(cfg->init == 0)
		{
			cfg->rmtChanCfg.gpio_num = dmx_pinz[i];
			cfg->ch_id = i;
			cfg->init = 1;
			ESP_LOGI(RMT_TAG,"First Init RMT channel %d", i);
		}
		else
		{
			ESP_LOGI(RMT_TAG,"Re-Init RMT channel %u", i);
			rmt_disable(cfg->rmtChanHan);
			ret = rmt_tx_wait_all_done(cfg->rmtChanHan, 200);
			if(ret != ESP_OK)ESP_LOGE(RMT_TAG,"'rmt_tx_wait_all_done()' returns (%d) %s\n", ret, esp_err_to_name(ret));
			ret = rmt_del_channel(cfg->rmtChanHan);
			if(ret != ESP_OK)ESP_LOGE(RMT_TAG, "'rmt_del_channel()' returns (%d) %s\n", ret, esp_err_to_name(ret));
		}
		cfg->rmtEncoderHan = NULL;
		cfg->rmtChanHan = NULL;

		if(dmx_pinz[i] == GPIO_NUM_NC) continue;
		isNrz = (cfg->isNrz > 0);
		ESP_LOGI(RMT_TAG,"RMT channel %u on pin %u as %s", i, dmx_pinz[i], isNrz?"NRZ":"DMX");
		cfg->rmtChanCfg.clk_src = RMT_CLK_SRC_DEFAULT; // select source clock
	 	
	    cfg->rmtChanCfg.mem_block_symbols = 48;//((8 * 64)/CHANNELS); // increase the block size can make the LED less flickering
	    cfg->rmtChanCfg.resolution_hz = isNrz?NRZ_RMT_RESOL_HZ:DMX_RMT_RESOL_HZ;
	    cfg->rmtChanCfg.trans_queue_depth = 2; // set the number of transactions that can be pending in the background
	    //ets_printf("rmt_channel %u Queue size %u\n", i, cfg->rmtChanCfg.trans_queue_depth);
	    cfg->rmtChanCfg.flags.invert_out = 0;
	    cfg->rmtChanCfg.flags.with_dma = false;
	    cfg->rmtChanCfg.flags.io_loop_back = 0;
	    cfg->rmtChanCfg.flags.io_od_mode = 0;	    
	    cfg->tx_cfg.flags.eot_level = (isNrz == 0);
		cfg->tx_cfg.flags.queue_nonblocking = 0;
		
		cfg->tx_cfg.loop_count = 0;
		
		ret = rmt_new_tx_channel(&cfg->rmtChanCfg, &cfg->rmtChanHan);
		if(ret != ESP_OK)
		{
			ESP_LOGE(RMT_TAG, "Failed to create new tx channel at %d: err(%d) %s", i, ret, esp_err_to_name(ret));
			continue;
		}
		else
		{
			rmt_enable(cfg->rmtChanHan);
			ESP_LOGI(RMT_TAG,"Chann %d done2, OK", i);
			#if USE_RMT_CB
			rmt_tx_register_event_callbacks(cfg->rmtChanHan, &rmt_cb, (void*)cfg);
			#endif
			if(isNrz)
				rmt_new_nrz_encoder(&cfg->rmtEncoderHan, i);
			//else
				//rmt_new_dmx_encoder(&cfg->rmtEncoderHan, i);
				
		}
	}
	ESP_LOGI(RMT_TAG,"Exiting %s", __FUNCTION__);
}


/*
these 2 following functions implement a lightweight data buffer update 
logic with minimal lock time and cost. they can't  be executed in parallel,
the logic assumes that they are called by same thread (sequentially) or if 
multiple threads may call them, application must ensure they are not executed in parallel

dmx_buffer_write : 
1. writes new data in "write buffer"
2. set new_pends flag to '1'
 .. then call dmx_buffer_update ...
dmx_buffer_update  
1. try lock the channel and if success
2. swap page number
3. clean new_pends flag
4. unlock
*/
//uint8_t dmx_buffer_write(uint8_t chan, uint8_t* data, uint32_t at, uint16_t aa,  uint16_t len)
//uint8_t dmx_buffer_write(const dmx_buff_pt_t* data)
//{
//	if(data->chan >= CHANNELS)
//	{
//		ets_printf("%s:channel error %u\n",__FUNCTION__,data->chan);
//		return(3);
//	}
//	if((data->len < 1) || (data->len > 512))
//	{
//		ets_printf("%s:len error %u, chan %u\n",__FUNCTION__, data->len, data->chan);
//		return(2);
//	}
//
//	dmx_data_t* d = &sys->data[data->chan];
//	
//	const uint8_t p = ((d->page + 1u) & 1u); // get "other page"
//	memcpy((void*)&d->buff[p].data[0], (void*)data->data, data->len);
//	d->buff[p].len = data->len;
//	d->buff[p].bt = esp_log_timestamp();
//	d->buff[p].at = data->at;
//	d->buff[p].aa = data->aa;
//	d->buff[p].seq = data->seq;
//	d->buff[p].pend = data->pend;
//	d->new_pends = 1;
//	return(p);
//}
//
//BaseType_t dmx_buffer_update(uint8_t chan)
//{
//	BaseType_t res = pdFAIL;
//	if(chan >= CHANNELS)
//	{
//		ets_printf("%s:channel error %u\n",__FUNCTION__,chan);
//		return(pdFAIL);
//	}
//
//	dmx_data_t* d = &sys->data[chan];
//	res = portTRY_ENTER_CRITICAL(&d->wlck, pdMS_TO_TICKS(10));
//	const uint8_t p = ((d->page & 1u) ^ 1u); // get "other page"
//	if(res == pdPASS)
//	{
//		d->page = p & 1;
//		d->new_pends = 0;
//		portEXIT_CRITICAL(&d->wlck);
//	}
//
//	return(res);
//}
//
//void dmx_buffer_set(uint8_t chan, uint8_t data, uint16_t len)
//{
//	dmx_data_t* d = &sys->data[chan];
//	const uint8_t p = ((d->page + 1u) & 1u); // get "other page"
//	memset((void*)&d->buff[p].data[0], data, len);
//	d->buff[p].len = len;
//	d->new_pends = 1;
//}

