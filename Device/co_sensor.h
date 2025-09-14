#ifndef __CO_SENSOR_H__
#define __CO_SENSOR_H__

#include "system.h"
#include "adc.h"

#define CO_HIGH_VALUE	1000

typedef enum
{
	CO_SENSOR_STATE_INIT = 0,
	CO_SENSOR_STATE_NORMAL = 1,
	CO_SENSOR_STATE_ALARM = 2,
	CO_SENSOR_STATE_FAULT = 3,
}co_sensor_state_t;

typedef enum
{
	CO_SENSOR_PROCESS_INIT = 0,
	CO_SENSOR_PROCESS_WORK = 1,
	
}co_sensor_process_t;


typedef struct
{
	co_sensor_state_t state;
	co_sensor_process_t process;
	
	uint16_t co_value;
	
	uint16_t co_ppm;
	
	float k;
	float b;
	
	float rs;
	
	uint16_t co_ppm_buf[10];
}co_sensor_device_t;

extern co_sensor_device_t co_device;

void co_sensor_device_init(co_sensor_device_t *co_dev);
uint8_t co_sensor_device_selfcheck(co_sensor_device_t *co_dev);

void co_sensor_device_task_handler(void *param);

#endif
