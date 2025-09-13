#ifndef __TEMPERATURE_SENSOR_H__
#define __TEMPERATURE_SENSOR_H__

#include "system.h"
#include "si2c.h"


#define TEMPERATURE_HIGH_VALUE		65.0
#define TEMPERATURE_RATIO			0.5
#define TEMP_BUF_LEN				24

typedef enum
{
	TEMP_SENSOR_STATE_INIT = 0,
	TEMP_SENSOR_STATE_NORMAL = 1,
	TEMP_SENSOR_STATE_ALARM = 2,
	TEMP_SENSOR_STATE_FAULT = 3,
}temp_sensor_state_t;

typedef struct
{
	si2c_device_t 	*si2c_dev;
	temp_sensor_state_t state;
	int16_t 		temperature_val;
	float    		temperature;
	float 			pre_temperature;
	float			temp_rate;
	
	float			temp_buf[TEMP_BUF_LEN];
	float			temp_max;
	float 			temp_min;
	uint16_t		pos;
	
	float 			k;
	float			b;
}temperature_sensor_device_t;



void temperature_sensor_device_init(temperature_sensor_device_t *sensor_dev);
uint8_t temperature_sensor_device_selfcheck(temperature_sensor_device_t *sensor_dev);
void temperature_sensor_device_task_handler(void *param);

void composite_detector_device_co_ratio_update(sys_run_info_t *info);
void composite_detector_device_temp_ratio_update(sys_run_info_t *info);
void composite_detector_device_id_update(sys_run_info_t *info);


extern temperature_sensor_device_t temperature_sensor_device;
extern si2c_device_t *p_si2c;

#endif

