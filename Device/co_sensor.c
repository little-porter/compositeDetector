#include "co_sensor.h"
#include "math.h"

co_sensor_device_t co_device;

void co_sensor_device_init(co_sensor_device_t *co_dev)
{
	co_dev->state = CO_SENSOR_STATE_INIT;
	co_dev->process = CO_SENSOR_PROCESS_INIT;
	
	co_dev->co_value = 0;
	co_dev->co_ppm = 0;
	
	co_dev->k = 1.0;
	co_dev->b = 1.0;
	
	co_dev->rs = 0;
}



uint8_t co_sensor_device_selfcheck(co_sensor_device_t *co_dev)
{
	uint16_t co_value = 0;
	co_value = adc_device.co;
	co_dev->co_value = co_value;
	
	if(co_value == 0)
	{
		return 1;
	}
	
	co_dev->rs = (4096-co_value)*49.9/co_value;
	
	if(co_dev->rs < 10.0f)
	{
		co_dev->state = CO_SENSOR_STATE_FAULT;
		return 1;
	}
	else
	{
		co_dev->state = CO_SENSOR_STATE_NORMAL;
		return 0;
	}
	
}


uint16_t co_sensor_low_filter(co_sensor_device_t *co_dev,uint16_t newvalue)
{
	uint16_t tempvalue = newvalue;
	for(int i=0; i<10; i++)
	{
		//调整最佳响应速率,当前值权重越大相应速率越快
		tempvalue = co_dev->co_ppm_buf[i]*0.5 + tempvalue*0.5;
		co_dev->co_ppm_buf[i] = tempvalue;
	}
	
	return tempvalue;
}

void co_sensor_device_check(co_sensor_device_t *co_dev)
{

	float newvalue = 0;
	
	if(co_dev->state == CO_SENSOR_STATE_FAULT)
	{
		co_sensor_device_selfcheck(co_dev);
		return;
	}
	
	co_dev->co_value = adc_device.co;
	
//	co_dev->co_ppm = co_dev->k * pow(co_dev->co_value,co_dev->b);
	
	co_dev->rs = (4096-adc_device.co)*4.99/adc_device.co;
	
	newvalue = co_dev->k * pow(co_dev->rs,co_dev->b) - 1000;  ///2
	
	if(newvalue > 3300)		newvalue = 3300;
	if(newvalue < 100)		newvalue = 0;
	
	co_dev->co_ppm = co_sensor_low_filter(co_dev,newvalue);
	
	co_dev->co_ppm = newvalue;
	
//		co_dev->co_ppm =5375 * exp(-0.12*co_dev->rs);
	
//	co_dev->co_ppm = -1.2573*pow(co_dev->rs,3) + 55.698*pow(co_dev->rs,2) -916.34*co_dev->rs+6392.8;
	
//	co_dev->co_ppm = -1864*log(co_dev->rs) + 5946.9;
	
}

void co_sensor_init_check(co_sensor_device_t *co_dev)
{
	uint16_t max = 0,min = 0;
	float max_rs = 0,min_rs = 0,temp = 0;
	max = adc_device.co_value[0];
	min = adc_device.co_value[0];
	for(int i=0;i<CO_BUF_LEN;i++)
	{
		if(adc_device.co_value[i] > max)
		{
			max = adc_device.co_value[i];
		}
		if(adc_device.co_value[i] < min)
		{
			min = adc_device.co_value[i];
		}
	}
	
	max_rs = (4096-max)*4.99/max;
	min_rs = (4096-min)*4.99/min;
	temp = max_rs  - min_rs;
	if(temp > 2)
	{
		co_dev->process = CO_SENSOR_PROCESS_WORK;
	}
	
}



void co_sensor_device_task_handler(void *param)
{
	co_sensor_device_t *co_dev = (co_sensor_device_t *)param;
	if(co_dev->state == CO_SENSOR_STATE_FAULT)
	{
		co_sensor_device_selfcheck(co_dev);
	}
	else if(co_dev->process == CO_SENSOR_PROCESS_INIT)
	{
		co_sensor_init_check(co_dev);
	}
	else
	{
		co_sensor_device_check(co_dev);
	}
}





