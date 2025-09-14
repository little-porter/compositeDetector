#include "led.h"

static led_device_t led_run = {
	.gpio_port.rcu_periph 	= RCU_GPIOC,
	.gpio_port.periph 		= GPIOC,
	.gpio_port.pin 			= GPIO_PIN_12,
	.state					= LED_BLINK,
	.valid					= SET,
};
static led_device_t led_err = {
	.gpio_port.rcu_periph 	= RCU_GPIOC,
	.gpio_port.periph 		= GPIOC,
	.gpio_port.pin 			= GPIO_PIN_11,
	.state					= LED_BLINK,
	.valid					= SET,
};
led_device_t *gp_led_device[LED_NUM] = {&led_run,&led_err};


void led_device_init(led_device_t *led_dev)
{	
	rcu_periph_clock_enable(led_dev->gpio_port.rcu_periph);
	
	gpio_mode_set(led_dev->gpio_port.periph,GPIO_MODE_OUTPUT,GPIO_PUPD_PULLDOWN,led_dev->gpio_port.pin);
	gpio_output_options_set(led_dev->gpio_port.periph,GPIO_OTYPE_PP,GPIO_OSPEED_25MHZ,led_dev->gpio_port.pin);
	
	if(led_dev->valid == SET)
	{
		gpio_bit_reset(led_dev->gpio_port.periph,led_dev->gpio_port.pin);
	}
	else
	{
		gpio_bit_set(led_dev->gpio_port.periph,led_dev->gpio_port.pin);
	}
}

static void led_device_on(led_device_t *led_dev)
{
	if(led_dev->valid == SET)
	{
		gpio_bit_set(led_dev->gpio_port.periph,led_dev->gpio_port.pin);
	}
	else
	{
		gpio_bit_reset(led_dev->gpio_port.periph,led_dev->gpio_port.pin);
	}
}

static void led_device_off(led_device_t *led_dev)
{
	if(led_dev->valid == SET)
	{
		gpio_bit_reset(led_dev->gpio_port.periph,led_dev->gpio_port.pin);
	}
	else
	{
		gpio_bit_set(led_dev->gpio_port.periph,led_dev->gpio_port.pin);
	}
}

static void led_device_blink(led_device_t *led_dev)
{
	if(SET == gpio_input_bit_get(led_dev->gpio_port.periph,led_dev->gpio_port.pin))
	{
		gpio_bit_reset(led_dev->gpio_port.periph,led_dev->gpio_port.pin);		
	}
	else
	{
		gpio_bit_set(led_dev->gpio_port.periph,led_dev->gpio_port.pin);
	}
}


void led_task_handler(void *param)
{
	led_device_t **led_dev =(led_device_t **)param;
	for(int i=0; i<LED_NUM; i++)
	{
		
		if((*(led_dev+i))->state == LED_BLINK)
		{
			led_device_blink(*(led_dev+i));
		}
		else if((*(led_dev+i))->state == LED_ON)
		{
			led_device_on(*(led_dev+i));
		}
		else
		{
			led_device_off(*(led_dev+i));
		}
	}	
}

