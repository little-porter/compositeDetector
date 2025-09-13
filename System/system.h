#ifndef __SYSTEM_H__
#define __SYSTEM_H__

#include <stdint.h>
#include <string.h>

#include "systick.h"

#include "gd32f4xx.h"

typedef enum{false = 0,true = ~false} bool;

#define COMPOSITE_DETECTOR_DEFAULT_ID	0x18FFBC02

#define COMPOSITE_DETECTOR_SET_ID_ID		0x18FFBCF1
#define COMPOSITE_DETECTOR_RESPOND_ID_ID	0x18FFBCF2


#define COMPOSITE_DETECTOR_SET_CO_K_ID	0x18FFBCF3

#define COMPOSITE_DETECTOR_SET_CO_B_ID	0x18FFBCF4
#define COMPOSITE_DETECTOR_CO_RESPOND_ID 0x18FFBCF5


#define COMPOSITE_DETECTOR_SET_TEMP_K_ID	0x18FFBCF6
#define COMPOSITE_DETECTOR_SET_TEMP_B_ID	0x18FFBCF7
#define COMPOSITE_DETECTOR_TEMP_RESPOND_ID	0x18FFBCF8

#define COMPOSITE_DETECTOR_SET_SMK_PWM_ID		0x18FFBCF9
#define COMPOSITE_DETECTOR_SMK_PWM_RESPOND_ID	0x18FFBCFA




#define COMPOSITE_DETECTOR_GET_CO_ID	0x18FFBCFB
#define COMPOSITE_DETECTOR_GET_TEMP_ID	0x18FFBCFC
#define COMPOSITE_DETECTOR_GET_SMK_ID	0x18FFBCFD


#define COMPOSITE_DETECTOR_SET_VALUE_ALARM_ID	0x18FFBCE1
#define COMPOSITE_DETECTOR_GET_VALUE_ALARM_ID	0x18FFBCE2
#define COMPOSITE_DETECTOR_RESPOND_VALUE_ALARM_ID	0x18FFBCE3


#define COMPOSITE_DETECTOR_GET_INFO_ID			0x18FFBCE4
#define COMPOSITE_DETECTOR_RESPOND_INFO_ID		0x18FFBCE5


#define OPEN_CAN_TIMER_SEND()	timer_enable(TIMER2)
#define CLOSE_CAN_TIMER_SEND()	timer_disable(TIMER2)


typedef struct
{
	rcu_periph_enum rcu_periph;
	uint32_t 		periph;
	uint32_t 		pin;
}sys_gpio_port_t;

typedef union
{
	float f_ratio;
	uint8_t u8_ratio[4];
	uint32_t u32_ratio;
}sys_ratio_t;


typedef struct
{
	uint32_t 	 id;
	sys_ratio_t	 co_k;
	sys_ratio_t  co_b;
	sys_ratio_t  temp_k;
	sys_ratio_t  temp_b;
	uint16_t	 pwm_value;
}sys_run_info_t;



typedef struct
{
	uint16_t ppm_high_value;
	uint16_t temp_high_value;
	sys_ratio_t 	temp_ratio;
}sys_alarm_threshold_t;





#endif
