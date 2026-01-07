/*
 * rmt_util.h
 *
 *  Created on: Dec 8, 2024
 *      Author: alex
 */

#ifndef MAIN_RMT_UTIL_H_
#define MAIN_RMT_UTIL_H_

#include "sys_includes.h"
#include "sys_types.h"

void rmt_sys_ini(void);
esp_err_t rmt_new_dmx_encoder(rmt_encoder_handle_t *ret_encoder, uint8_t id);
//void player(void* arg);
//void rmt_init2(void);
esp_err_t doSendData(void);
#endif /* MAIN_RMT_UTIL_H_ */
