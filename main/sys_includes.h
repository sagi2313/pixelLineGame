/*
 * sys_includes.h
 *
 *  Created on: Dec 26, 2024
 *      Author: alex
 */

#ifndef MAIN_SYS_INCLUDES_H_
#define MAIN_SYS_INCLUDES_H_

#include <stdbool.h>
#include <unistd.h>
#include <stdint.h>
#include "esp_check.h"
#include "esp_err.h"
#include "sdkconfig.h"
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "arpa/inet.h"
#include "esp_system.h"
#include "sys/time.h"
#include "sys/stat.h"
#include "errno.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/timers.h"
#include "freertos/event_groups.h"
#include "string.h"
#include "time.h"
#include "driver/gpio.h"
#include "hal/rmt_types.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "esp_attr.h"
#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "lwip/dns.h"
#include "esp_eth.h"
#include "esp_mac.h"
#include "esp_netif_types.h"
#include "esp_netif.h"
#include "esp_eth_netif_glue.h"
#include "esp_netif_ip_addr.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_types.h"
//#include "cJSON.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_http_server.h"
#include "esp_app_desc.h"
#include "esp_wifi.h"
#include "esp_wifi_types.h"
#include "esp_wifi_netif.h"
#include "gameTypes.h"
#include "rmt_utils.h"
#include "rom/ets_sys.h"

#ifndef likely
#define likely(x)       __builtin_expect((x),1)
#endif
#ifndef unlikely
#define unlikely(x)     __builtin_expect((x),0)
#endif

#ifndef MIN
#define MIN(A,B) ((A>B)?B:A)
#endif
#ifndef MAX
#define MAX(A,B) ((A<B)?B:A)
#endif

extern uint32_t ets_get_cpu_frequency(void);
extern int ets_printf(const char *fmt, ...);

#endif /* MAIN_SYS_INCLUDES_H_ */
