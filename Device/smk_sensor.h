#ifndef __SMK_SENSOR_H__
#define __SMK_SENSOR_H__


#include "system.h"

#include "adc.h"


#define SMK_ALAEM_DOWN		0.08f
#define SMK_ALAEM_RISE		0.05f



typedef enum
{
	SMK_SENSOR_STATE_INIT = 0,
	SMK_SENSOR_STATE_NORMAL = 1,
	SMK_SENSOR_STATE_ALARM = 2,
	SMK_SENSOR_STATE_FAULT = 3,
}smk_sensor_state_t;

typedef struct
{
	rcu_periph_enum rcu_timer_periph;
	uint32_t timer_periph;
	
	uint16_t smk_value;
	
	uint16_t smk_init_value;
	
	uint16_t min;
	uint16_t max;
	
	smk_sensor_state_t state;
	
	
}smk_sensor_device_t;

extern smk_sensor_device_t smk_sensor_device;

void smk_sensor_device_init(smk_sensor_device_t *sensor_dev);

uint8_t smk_sensor_device_selfcheck(smk_sensor_device_t *sensor_dev);

void smk_sensor_device_task_handler(void *param);
void smk_sensor_device_task_handler1(void *param);

#endif
