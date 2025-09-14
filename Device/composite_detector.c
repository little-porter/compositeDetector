#include "composite_detector.h"

sys_run_info_t run_info;
composite_detector_device_t detector_device;


void composite_detector_device_co_ratio_update(sys_run_info_t *info)
{
	detector_device.co_device.k = info->co_k.f_ratio;
	detector_device.co_device.b = info->co_b.f_ratio;
}

void composite_detector_device_temp_ratio_update(sys_run_info_t *info)
{
	detector_device.temp_device.k = info->temp_k.f_ratio;
	detector_device.temp_device.b = info->temp_b.f_ratio;
}

void composite_detector_device_id_update(sys_run_info_t *info)
{
	can_device.id = info->id;	
}

void composite_detector_device_smk_pwm_update(sys_run_info_t *info)
{
	timer_channel_output_pulse_value_config(detector_device.smk_device.timer_periph,TIMER_CH_3,info->pwm_value);
	timer_channel_output_state_config(detector_device.smk_device.timer_periph,TIMER_CH_3,ENABLE);
}


void composite_detector_device_init(composite_detector_device_t *detector_dev)
{
	temperature_sensor_device_t *temp_dev = &detector_dev->temp_device;
	co_sensor_device_t *co_dev = &detector_dev->co_device;
	smk_sensor_device_t *smk_dev = &detector_dev->smk_device;
	
	detector_dev->flag.sta = DETECTOR_STATE_INIT;
	detector_dev->flag.alarm_level = DETECTOR_ALARM_LEVEL0;
	detector_dev->flag.frame_num = DETECTOR_FRAME_FIRST;
	
	detector_dev->alarm.smk_light = DETECTOR_SMK_STATE_INIT;
	detector_dev->alarm.co = DETECTOR_CO_STATE_INIT;
	detector_dev->alarm.temp = DETECTOR_TEMP_STATE_INIT;
	detector_dev->alarm.smk_electric = DETECTOR_SMK_STATE_INIT;
	
	detector_dev->info.valve = 0;
	detector_dev->info.temp_rate = 0;
	detector_dev->info.reserve = 0;
	
	detector_dev->temp_value = 0;
	detector_dev->co_value = 0;
	
	detector_dev->smk_light = 0;
	
	detector_dev->temp_alarm_falg = false;
	detector_dev->co_alarm_flag = false;
	detector_dev->smk_alarm_flag = false;
	detector_dev->temp_alarm_times = 0;
	detector_dev->co_alarm_times = 0;
	detector_dev->smk_alarm_times = 0;
	
	detector_dev->alarm_threshold.ppm_high_value = CO_HIGH_VALUE;
	detector_dev->alarm_threshold.temp_high_value = TEMPERATURE_HIGH_VALUE;
	detector_dev->alarm_threshold.temp_ratio.f_ratio = TEMPERATURE_RATIO;
	
	//读取报警阈值
	log_sys_alarm_threshold_read(&detector_dev->alarm_threshold);
	
	//读取运行时间
	log_run_times_read(&log_info.time);
	//读取消息头
	log_title_info_get(&log_title);
	//读取运行信息
	log_sys_run_info_read(&run_info);
	
	co_sensor_device_init(co_dev);
	
	smk_dev->timer_periph = TIMER1;
	smk_dev->rcu_timer_periph = RCU_TIMER1;
	smk_dev->smk_value = 0;
	smk_dev->state = SMK_SENSOR_STATE_NORMAL;
	smk_sensor_device_init(smk_dev);
	
	temp_dev->si2c_dev = p_si2c;
	temperature_sensor_device_init(temp_dev);
	
	composite_detector_device_co_ratio_update(&run_info);
	composite_detector_device_temp_ratio_update(&run_info);
	composite_detector_device_id_update(&run_info);
}


void composite_detector_device_selfcheck(composite_detector_device_t *detector_dev)
{
	temperature_sensor_device_t *temp_dev = &detector_dev->temp_device;
	co_sensor_device_t *co_dev = &detector_dev->co_device;
	smk_sensor_device_t *smk_dev = &detector_dev->smk_device;
	
	//打开CAN定时器发送
	OPEN_CAN_TIMER_SEND();
	
	detector_dev->flag.sta = DETECTOR_STATE_SELFTEST;
	uint16_t check_num = 0;
	uint8_t smk_check = smk_sensor_device_selfcheck(smk_dev);
	uint8_t co_check = co_sensor_device_selfcheck(co_dev);
	uint8_t temp_check = temperature_sensor_device_selfcheck(temp_dev);
	
	check_num = smk_check<<0 | co_check<<1 | temp_check<<2; 
	
	if(check_num)
	{
		detector_dev->flag.sta = DETECTOR_STATE_FAULT;
		gp_led_device[LED_ERR]->state = LED_ON;
	}
	else
	{
		detector_dev->flag.sta = DETECTOR_STATE_NORMAL;
	}
	
	if(smk_check)
	{
		detector_dev->alarm.smk_light = DETECTOR_SMK_STATE_FAULT;
		log_smk_fault_write();
	}
	else
	{
		detector_dev->alarm.smk_light = DETECTOR_SMK_STATE_NORMAL;		
	}
	
	if(co_check)
	{
		detector_dev->alarm.co = DETECTOR_CO_STATE_FAULT;
		log_co_fault_write();
	}
	else
	{
		detector_dev->alarm.co = DETECTOR_CO_STATE_NORMAL;
	}
	
	if(temp_check)
	{
		detector_dev->alarm.temp = DETECTOR_TEMP_STATE_FAULT;
		log_temp_fault_write();
	}
	else
	{
		detector_dev->alarm.temp = DETECTOR_TEMP_STATE_NORMAL;
	}
	
	//自检完成后关闭CAN定时器发送
	CLOSE_CAN_TIMER_SEND();
}


void composite_detector_device_task_handler(void *param)
{
	composite_detector_device_t *detector_dev = (composite_detector_device_t *)param;
	
	temperature_sensor_device_t *temp_dev = &detector_dev->temp_device;
	co_sensor_device_t *co_dev = &detector_dev->co_device;
	smk_sensor_device_t *smk_dev = &detector_dev->smk_device;
	
	uint8_t alarm_num = 0;
	
	//温度探测，高阈值和温升率
	if(detector_dev->alarm.temp == DETECTOR_TEMP_STATE_FAULT)
	{
		uint8_t temp_check = temperature_sensor_device_selfcheck(temp_dev);
		if(temp_check)
		{
			detector_dev->alarm.temp = DETECTOR_TEMP_STATE_FAULT;
		}
		else
		{
			detector_dev->alarm.temp = DETECTOR_TEMP_STATE_NORMAL;
		}
	}
	else
	{
		temperature_sensor_device_task_handler(temp_dev);
		if((temp_dev->temperature >= detector_dev->alarm_threshold.temp_high_value) || (temp_dev->temp_rate > detector_dev->alarm_threshold.temp_ratio.f_ratio))
		{
			detector_dev->alarm.temp = DETECTOR_TEMP_STATE_ALARM;
			detector_dev->temp_alarm_times = DETECTOR_DEFAULT_ALARM_TIMES;
			if(detector_dev->temp_alarm_falg == true)
			{
				log_temp_alarm_write(temp_dev->temperature);
				detector_dev->temp_alarm_falg = false;
			}
			
			detector_dev->temp_value = temp_dev->temperature;
		
			if(temp_dev->temp_rate > detector_dev->alarm_threshold.temp_ratio.f_ratio)
			{
				detector_dev->info.temp_rate = 1;
			}
			else
			{
				detector_dev->info.temp_rate = 2;
			}
			
		}
		else
		{
			if(detector_dev->temp_alarm_times != 0) 
			{
				detector_dev->temp_alarm_times--;
			}
			else
			{
				detector_dev->alarm.temp = DETECTOR_TEMP_STATE_NORMAL;
				
				detector_dev->temp_value = temp_dev->temperature;
		
				
				detector_dev->info.temp_rate = 2;
			
			}
			detector_dev->temp_alarm_falg = true;
		}
		
	}
	
	//一氧化碳检测
	if(detector_dev->alarm.co == DETECTOR_CO_STATE_FAULT)
	{
		uint8_t co_check = co_sensor_device_selfcheck(co_dev);
		if(co_check)
		{
			detector_dev->alarm.co = DETECTOR_CO_STATE_FAULT;
		}
		else
		{
			detector_dev->alarm.co = DETECTOR_CO_STATE_NORMAL;
		}
	}
	else
	{
		co_sensor_device_task_handler(co_dev);
		if(co_dev->co_ppm >= detector_dev->alarm_threshold.ppm_high_value)
		{
			detector_dev->alarm.co = DETECTOR_CO_STATE_ALARM;
			detector_dev->co_alarm_times = DETECTOR_DEFAULT_ALARM_TIMES;
			if(detector_dev->co_alarm_flag == true)
			{
				log_co_alarm_write(co_dev->co_ppm);
				detector_dev->co_alarm_flag = false;
			}
			
			detector_dev->co_value = co_dev->co_ppm;
			
		}
		else
		{
			if(detector_dev->co_alarm_times != 0)
			{
				detector_dev->co_alarm_times--;
			}
			else
			{
				detector_dev->alarm.co = DETECTOR_CO_STATE_NORMAL;
							
				detector_dev->co_value = co_dev->co_ppm;

			}		
			detector_dev->co_alarm_flag = true;
		}
		
		
	}
	
	//烟雾检测
	if(detector_dev->alarm.smk_light == DETECTOR_SMK_STATE_FAULT)
	{
		uint8_t smk_check = smk_sensor_device_selfcheck(smk_dev);
		
		if(smk_check)
		{
			detector_dev->alarm.smk_light = DETECTOR_SMK_STATE_FAULT;
		}
		else
		{
			detector_dev->alarm.smk_light = DETECTOR_SMK_STATE_NORMAL;		
		}
	}
	else
	{
//		smk_sensor_device_task_handler(smk_dev);
		smk_sensor_device_task_handler1(smk_dev);
		if(smk_dev->state == SMK_SENSOR_STATE_ALARM)
		{
			detector_dev->smk_light = 1;
			detector_dev->alarm.smk_light = DETECTOR_SMK_STATE_ALARM;
			detector_dev->smk_alarm_times = DETECTOR_DEFAULT_ALARM_TIMES;
			if(detector_dev->smk_alarm_flag == true)
			{
				log_smk_alarm_write(smk_dev->smk_value);
				detector_dev->smk_alarm_flag = false;
			}
			
		}
		else
		{

			if(detector_dev->smk_alarm_times != 0)
			{
				detector_dev->smk_alarm_times--;
			}
			else
			{
				detector_dev->smk_light = 0;
				detector_dev->alarm.smk_light = DETECTOR_SMK_STATE_NORMAL;
			}
			detector_dev->smk_alarm_flag = true;
		}
//		detector_dev->co_value = smk_dev->max;
//		detector_dev->smk_light = smk_dev->min;
		
//		detector_dev->smk_light = smk_dev->smk_value;
	}
	
	//报警等级判断
	if(detector_dev->alarm.smk_light == DETECTOR_SMK_STATE_ALARM) alarm_num++;
	if(detector_dev->alarm.co == DETECTOR_CO_STATE_ALARM)	alarm_num++;
	if(detector_dev->alarm.temp == DETECTOR_TEMP_STATE_ALARM)	alarm_num++;
	
	switch(alarm_num)
	{
		case 0:
			detector_dev->flag.alarm_level = DETECTOR_ALARM_LEVEL0;
			break;
		case 1:
			detector_dev->flag.alarm_level = DETECTOR_ALARM_LEVEL3;
			break;
		case 2:
			detector_dev->flag.alarm_level = DETECTOR_ALARM_LEVEL2;
			break;
		case 3:
			detector_dev->flag.alarm_level = DETECTOR_ALARM_LEVEL1;
			break;
		default:
			detector_dev->flag.alarm_level = DETECTOR_ALARM_LEVEL0;
			break;
	}
	
	if((detector_dev->alarm.temp == DETECTOR_TEMP_STATE_FAULT) || (detector_dev->alarm.co == DETECTOR_CO_STATE_FAULT) || (detector_dev->alarm.smk_light == DETECTOR_SMK_STATE_FAULT))
	{
		detector_dev->flag.sta = DETECTOR_STATE_FAULT;
	}
	else if(alarm_num > 0)
	{
		detector_dev->flag.sta = DETECTOR_STATE_ALARM;
	}
	else
	{
		detector_dev->flag.sta = DETECTOR_STATE_NORMAL;
		gp_led_device[LED_ERR]->state = LED_OFF;
	}
	
	
	
}




