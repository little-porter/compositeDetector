#ifndef __COMPOSITE_DETECTOR_H__
#define __COMPOSITE_DETECTOR_H__

#include "system.h"

#include "smk_sensor.h"
#include "co_sensor.h"
#include "temperature_sensor.h"

#include "log.h"
#include "led.h"

//报警状态和报警值保持3s = 500ms*6
#define DETECTOR_DEFAULT_ALARM_TIMES	60



typedef enum
{
	DETECTOR_STATE_INIT 	= 0,
	DETECTOR_STATE_SELFTEST = 1,
	DETECTOR_STATE_NORMAL	= 2,
	DETECTOR_STATE_FAULT	= 3,
	DETECTOR_STATE_ALARM	= 4,
}composite_detector_state_t;

typedef enum
{
	DETECTOR_ALARM_LEVEL0 = 0,
	DETECTOR_ALARM_LEVEL1 = 1,
	DETECTOR_ALARM_LEVEL2 = 2,
	DETECTOR_ALARM_LEVEL3 = 3,
	DETECTOR_ALARM_LEVEL4 = 4,
}composite_detector_alarm_level_t;

typedef enum
{
	DETECTOR_FRAME_FIRST  = 0,
	DETECTOR_FRAME_SECOND = 1,
}composite_detector_frame_t;

typedef enum
{
	DETECTOR_SMK_STATE_INIT = 0,
	DETECTOR_SMK_STATE_NORMAL = 2,
	DETECTOR_SMK_STATE_ALARM  = 1,
	DETECTOR_SMK_STATE_FAULT  = 3,
}composite_detector_smk_state_t;

typedef enum
{
	DETECTOR_TEMP_STATE_INIT = 0,
	DETECTOR_TEMP_STATE_NORMAL = 2,
	DETECTOR_TEMP_STATE_ALARM  = 1,
	DETECTOR_TEMP_STATE_FAULT  = 3,
}composite_detector_temp_state_t;

typedef enum
{
	DETECTOR_CO_STATE_INIT = 0,
	DETECTOR_CO_STATE_NORMAL = 2,
	DETECTOR_CO_STATE_ALARM  = 1,
	DETECTOR_CO_STATE_FAULT  = 3,
}composite_detector_co_state_t;

typedef struct
{
	composite_detector_state_t  		sta  		: 4;
	composite_detector_alarm_level_t  	alarm_level : 3;
	composite_detector_frame_t  		frame_num 	: 1;
}composite_detector_flag_t;

typedef struct
{
	composite_detector_smk_state_t  smk_light   : 2;
	composite_detector_co_state_t  	co 			: 2;
	composite_detector_temp_state_t temp 	  	: 2;
	composite_detector_smk_state_t  smk_electric: 2;
}composite_detector_alarm_t;

typedef struct
{
	uint8_t  valve  	: 2;
	uint8_t  temp_rate 	: 2;
	uint8_t  reserve 	: 4;
}composite_detector_info_t;


typedef struct
{
	temperature_sensor_device_t temp_device;
	co_sensor_device_t co_device;
	smk_sensor_device_t smk_device;
//	can_device_t can_device;
	
	composite_detector_flag_t  	flag;
	composite_detector_alarm_t 	alarm;
	composite_detector_info_t  	info;
	
	int16_t				   		temp_value;
	uint16_t                   	co_value;
	
	uint16_t  				   	smk_light;
	
	
	bool 						temp_alarm_falg;
	bool						co_alarm_flag;
	bool						smk_alarm_flag;
	uint8_t						temp_alarm_times;
	uint8_t						co_alarm_times;
	uint8_t						smk_alarm_times;
	
	
	sys_alarm_threshold_t			alarm_threshold;
}composite_detector_device_t;

extern composite_detector_device_t detector_device;


void composite_detector_device_init(composite_detector_device_t *detector_dev);
void composite_detector_device_selfcheck(composite_detector_device_t *detector_dev);

void composite_detector_device_task_handler(void *param);

void composite_detector_device_id_update(sys_run_info_t *info);

void composite_detector_device_smk_pwm_update(sys_run_info_t *info);

#include "can.h"

#endif

