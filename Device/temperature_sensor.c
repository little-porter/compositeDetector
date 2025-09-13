#include "temperature_sensor.h"

static si2c_device_t si2c_device = {
	.scl.rcu_periph = RCU_GPIOB,
	.scl.periph		= GPIOB,
	.scl.pin		= GPIO_PIN_10,
	.sda.rcu_periph = RCU_GPIOB,
	.sda.periph		= GPIOB,
	.sda.pin		= GPIO_PIN_11,
	.addr			= 0x48,	
};

si2c_device_t *p_si2c = &si2c_device;


temperature_sensor_device_t temperature_sensor_device = {
	.si2c_dev = &si2c_device,
	.temperature_val = 0,
	.temperature     = 0,	
};

typedef enum
{
	TQM75N_TEMP_REG  = 0,
	TQM75N_CONF_REG  = 1,
	TQM75N_THYST_REG = 2,
	TQM75N_TOS_REG   = 3,
	
}TQM75N_reg_t;



void temperature_sensor_device_init(temperature_sensor_device_t *sensor_dev)
{
	si2c_device_t *si2c_dev = sensor_dev->si2c_dev;
	si2c_device_init(si2c_dev);
	
	sensor_dev->state = TEMP_SENSOR_STATE_INIT;
	sensor_dev->temperature_val = 0;
	sensor_dev->temperature		= 0;
	
	sensor_dev->k = 1;
	sensor_dev->b = 0;
//	temperature_sensor_device_temp_read(sensor_dev);
}


void temperature_sensor_device_reg_config(temperature_sensor_device_t *sensor_dev,TQM75N_reg_t reg,uint16_t data)
{
	si2c_device_t *si2c_dev = sensor_dev->si2c_dev;
	
	si2c_ops.start(si2c_dev);
	si2c_ops.write_data(si2c_dev,si2c_dev->addr<<1);
	si2c_ops.recive_ack(si2c_dev);
	si2c_ops.write_data(si2c_dev,reg);
	si2c_ops.recive_ack(si2c_dev);
	si2c_ops.write_data(si2c_dev,data&0xFF);
	si2c_ops.recive_ack(si2c_dev);
	si2c_ops.stop(si2c_dev);
}






void temperature_sensor_device_temp_read(temperature_sensor_device_t *sensor_dev)
{
	si2c_device_t *si2c_dev = sensor_dev->si2c_dev;
	int16_t temperature = 0;
	float   ftemperature = 0;
	
	si2c_ops.start(si2c_dev);
	si2c_ops.write_data(si2c_dev,si2c_dev->addr<<1);
	si2c_ops.recive_ack(si2c_dev);

	si2c_ops.write_data(si2c_dev,TQM75N_TEMP_REG);
	si2c_ops.recive_ack(si2c_dev);

	si2c_ops.stop(si2c_dev);
	
	si2c_ops.start(si2c_dev);
	si2c_ops.write_data(si2c_dev,(si2c_dev->addr<<1)|0x01);
	si2c_ops.recive_ack(si2c_dev);
	temperature |= si2c_ops.read_data(si2c_dev) << 8;
	si2c_ops.send_ack(si2c_dev,1);
	
	temperature |= si2c_ops.read_data(si2c_dev);
	si2c_ops.send_ack(si2c_dev,0);
	si2c_ops.stop(si2c_dev);
	
	sensor_dev->temperature_val = temperature;
	if(temperature&0x80)
		ftemperature = (temperature>>5)*0.125;
	else
		ftemperature = 0 - (~((temperature>>5)-1))*0.125;
	
//	sensor_dev->pre_temperature = sensor_dev->temperature;
	sensor_dev->temperature = sensor_dev->k * ftemperature + sensor_dev->b;
	

	
	for(int i=0; i<TEMP_BUF_LEN; i++)
	{
		if(i == TEMP_BUF_LEN-1)
		{
			sensor_dev->temp_buf[i] = sensor_dev->temperature;
		}
		else
		{
			sensor_dev->temp_buf[i] = sensor_dev->temp_buf[i+1];
		}
	}
	
	
	sensor_dev->temp_rate = sensor_dev->temp_buf[TEMP_BUF_LEN-1] - sensor_dev->temp_buf[0];
	if(sensor_dev->temp_rate < 0) 	sensor_dev->temp_rate = 0;
}



void temperature_sensor_device_task_handler(void *param)
{
	temperature_sensor_device_t *sensor_dev = (temperature_sensor_device_t *)param;
	static uint8_t cnt = 0;
	cnt++;
	cnt %= 10;
	
	//500ms进行一次温度检测
	if(cnt == 1)
	{
		temperature_sensor_device_temp_read(sensor_dev);
	}
	
//	sensor_dev->temp_rate = (sensor_dev->temperature - sensor_dev->pre_temperature);
}


uint8_t temperature_sensor_device_selfcheck(temperature_sensor_device_t *sensor_dev)
{
	si2c_device_t *si2c_dev = sensor_dev->si2c_dev;
	uint8_t ack = 0,ret = 0;
	for(int i=0; i<3; i++)
	{
		si2c_ops.start(si2c_dev);
		si2c_ops.write_data(si2c_dev,si2c_dev->addr<<1);
		ack = si2c_ops.recive_ack(si2c_dev);
		si2c_ops.stop(si2c_dev);
		
		if(ack == 1) break;
		
		delay_1ms(10);
	}
	
	if(ack)
	{
		temperature_sensor_device_temp_read(sensor_dev);
		for(int i=0; i<TEMP_BUF_LEN; i++)
		{
			sensor_dev->temp_buf[i] = sensor_dev->temperature;
		}
		sensor_dev->state = TEMP_SENSOR_STATE_NORMAL;
		ret = 0;
	}
	else
	{
		sensor_dev->state = TEMP_SENSOR_STATE_FAULT;
		ret = 1;
	}
	
	return ret;
}



