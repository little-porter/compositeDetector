#ifndef __LED_H__
#define __LED_H__

#include "system.h"

#define LED_NUM	2

#define LED_RUN	0
#define LED_ERR 1

typedef enum
{
	LED_OFF = 0,
	LED_ON,
	LED_BLINK,
	
}led_state_t;

typedef struct
{
	sys_gpio_port_t gpio_port;
	
	led_state_t state;
	
	FlagStatus valid;
}led_device_t;


void led_device_init(led_device_t *led_dev);
void led_task_handler(void *param);


extern led_device_t *gp_led_device[LED_NUM];


#endif
