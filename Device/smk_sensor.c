#include "smk_sensor.h"

/************************************************
PWM频率10kHz
************************************************/

smk_sensor_device_t smk_sensor_device = {
	.rcu_timer_periph = RCU_TIMER1,
	.timer_periph     = TIMER1,
	
	.smk_value		  = 0,
	.state			  = SMK_SENSOR_STATE_NORMAL,
};

void smk_sensor_device_init(smk_sensor_device_t *sensor_dev)
{
	rcu_periph_clock_enable(RCU_GPIOB);
	
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_2);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ,GPIO_PIN_2);
	gpio_af_set(GPIOB, GPIO_AF_1, GPIO_PIN_2);
	
	timer_oc_parameter_struct timer_ocintpara;
    timer_parameter_struct timer_initpara;

    rcu_periph_clock_enable(sensor_dev->rcu_timer_periph);
    rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL4);

    timer_deinit(sensor_dev->timer_periph);

    /* TIMER1 configuration */
    timer_initpara.prescaler         = 167;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 99;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(sensor_dev->timer_periph,&timer_initpara);

    /* CH1,CH2 and CH3 configuration in PWM mode */
    timer_ocintpara.ocpolarity  = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate = TIMER_CCX_ENABLE;
    timer_ocintpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.outputnstate = TIMER_CCXN_DISABLE;
    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    timer_channel_output_config(sensor_dev->timer_periph,TIMER_CH_3,&timer_ocintpara);
    

    /* CH1 configuration in PWM mode1,duty cycle 25% */
    timer_channel_output_pulse_value_config(sensor_dev->timer_periph,TIMER_CH_3,0);
    timer_channel_output_mode_config(sensor_dev->timer_periph,TIMER_CH_3,TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(sensor_dev->timer_periph,TIMER_CH_3,TIMER_OC_SHADOW_DISABLE);


    /* auto-reload preload enable */
    timer_auto_reload_shadow_enable(sensor_dev->timer_periph);
	
	timer_channel_output_state_config(sensor_dev->timer_periph,TIMER_CH_3,DISABLE);
    /* auto-reload preload enable */
    timer_enable(sensor_dev->timer_periph);
	
	sensor_dev->smk_value = 0;
	sensor_dev->state = SMK_SENSOR_STATE_INIT;
}


#include "can.h"
void smk_check_push(uint8_t check,uint16_t ad1,uint16_t ad2)
{
	can_trasnmit_message_struct transmit_message;
	transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= COMPOSITE_DETECTOR_CO_RESPOND_ID;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
	transmit_message.tx_data[0] = check;
	transmit_message.tx_data[1] = ad1>>8;
	transmit_message.tx_data[2] = ad1&0xFF;
	transmit_message.tx_data[3] = ad2>>8;
	transmit_message.tx_data[4] = ad2&0xFF;
	transmit_message.tx_data[5] = check;
	transmit_message.tx_data[6] = check;
	transmit_message.tx_data[7] = check;
	
	extern void can_device_push_to_tx_fifo(can_device_t *can_dev,can_trasnmit_message_struct *tx_msg);
	can_device_push_to_tx_fifo(&can_device,&transmit_message);
	
}

uint8_t smk_sensor_device_selfcheck(smk_sensor_device_t *sensor_dev)
{
	uint8_t num = 0,check_num = 0;
	uint16_t smk_value = 0;
	uint32_t smk_temp = 0;
	
	//检测PWM高为0时，对应采样值
	timer_channel_output_pulse_value_config(sensor_dev->timer_periph,TIMER_CH_3,0);
	timer_channel_output_state_config(sensor_dev->timer_periph,TIMER_CH_3,ENABLE);
	delay_1ms(150);
	memset(adc_device.smk_value,0,60);
	adc_device.smk_pos = 0;
	

	while(adc_device.smk_pos < 5){};
	
	
	num = adc_device.smk_pos;

	for(int i=0; i<num-1; i++)
	{
		smk_temp += adc_device.smk_value[59-i];
	}
	if(num > 1)
	{
		smk_value = smk_temp/(num-1);
	}

	if(smk_value >= 200)
	{
		check_num |= 1;
	}
	//检测PWM高为1时，对应采样值
	timer_channel_output_pulse_value_config(sensor_dev->timer_periph,TIMER_CH_3,100);
	timer_channel_output_state_config(sensor_dev->timer_periph,TIMER_CH_3,ENABLE);
	delay_1ms(200);
	smk_value = 0;
	smk_temp  = 0;
	
	memset(adc_device.smk_value,0,60);
	adc_device.smk_pos = 0;
	
	while(adc_device.smk_pos < 5){};
	
	num = adc_device.smk_pos;

	for(int i=0; i<num-1; i++)
	{
		smk_temp += adc_device.smk_value[59-i];
	}
	if(num > 1)
	{
		smk_value = smk_temp/(num-1);
	}
	
	if(smk_value <= 1500)		// || smk_value>=4000
	{
		check_num |= 1<<1;
	}
	
	extern sys_run_info_t run_info;
	timer_channel_output_pulse_value_config(sensor_dev->timer_periph,TIMER_CH_3,run_info.pwm_value);
	timer_channel_output_state_config(sensor_dev->timer_periph,TIMER_CH_3,ENABLE);
	delay_1ms(200);			//烟雾传感器光稳定时间大于150ms
	
	
	//等待采样值填满
	memset(adc_device.smk_value,0,60);
	adc_device.smk_pos = 0;
	while(adc_device.smk_pos != 60){};
	
	smk_temp = 0;		
	for(int i=50; i<SMK_BUF_LEN;i++)
	{
		smk_temp += adc_device.smk_value[i];
	}
	sensor_dev->smk_init_value = smk_temp/10;


	if(check_num)
	{
		sensor_dev->state = SMK_SENSOR_STATE_FAULT;
		return 1;
	}
	else
	{
		sensor_dev->state = SMK_SENSOR_STATE_NORMAL;
		return 0;
	}
}




void smk_sensor_device_task_handler(void *param)
{
	smk_sensor_device_t *smk_dev = (smk_sensor_device_t *)param;
	
	uint32_t smk_temp = 0;
	uint16_t smk_min = 0,smk_max = 0;
	uint16_t smk_value[SMK_BUF_LEN];
	memset(smk_value,0,SMK_BUF_LEN*2);
	memcpy(smk_value,adc_device.smk_value,SMK_BUF_LEN*2);
	
	smk_min = smk_value[0];
	smk_max = smk_value[0];
	for(int i=0; i<SMK_BUF_LEN; i++)
	{
		if(smk_value[i] >= smk_max)
		{
			smk_max = smk_value[i];
		}
		
		if(smk_value[i] <= smk_min)
		{
			smk_min = smk_value[i];
		}
		smk_temp += smk_value[i];
	}
	smk_dev->max = smk_max;
	smk_dev->min = smk_min;
	
	float smk_rate = (smk_max - smk_min)*1.0/smk_max;
	if(smk_rate > 0.10f)
	{
		smk_dev->state = SMK_SENSOR_STATE_ALARM;
	}
	else
	{
		smk_dev->state = SMK_SENSOR_STATE_NORMAL;
	}
	
	smk_dev->smk_value = smk_temp/SMK_BUF_LEN;
	
	
}


void smk_sensor_device_task_handler1(void *param)
{
	smk_sensor_device_t *smk_dev = (smk_sensor_device_t *)param;
	
	
	uint16_t smk_min = 0,smk_max = 0;
	uint16_t smk_value[SMK_BUF_LEN];
	memset(smk_value,0,SMK_BUF_LEN*2);
	memcpy(smk_value,adc_device.smk_value,SMK_BUF_LEN*2);
	
//	smk_dev->min = smk_value[SMK_BUF_LEN-1];
	
	if(smk_dev->state == SMK_SENSOR_STATE_NORMAL)
	{
		smk_max = smk_value[0];
		smk_min = smk_value[SMK_BUF_LEN-1];
		
		smk_dev->max = smk_max;
		smk_dev->min = smk_min;
		
		float smk_rate = 0,smk_init_rate = 0;
		
		//缓慢下降检测,当采集值小于初始化值10%时报警
		if(smk_dev->smk_init_value > smk_min)
		{
			smk_init_rate = (smk_dev->smk_init_value - smk_min)*1.0/smk_dev->smk_init_value;
		}
		
		//迅速下将检测，窗口值发生突变时报警
		if(smk_max > smk_min)
		{
			smk_rate = (smk_max - smk_min)*1.0/smk_max;
		}
			
		smk_dev->smk_value = smk_min;
		if((smk_rate > SMK_ALAEM_DOWN) || (smk_init_rate > SMK_ALAEM_DOWN))
		{
			smk_dev->state = SMK_SENSOR_STATE_ALARM;
		}
	}
	else if(smk_dev->state == SMK_SENSOR_STATE_ALARM)
	{
		float smk_rate = 0;
		if(smk_value[SMK_BUF_LEN-1] > smk_dev->smk_value)
		{
			smk_rate = (smk_value[SMK_BUF_LEN-1] - smk_dev->smk_value)*1.0/smk_value[SMK_BUF_LEN-1];
		}
		if(smk_rate > SMK_ALAEM_RISE)
		{
			smk_dev->state = SMK_SENSOR_STATE_NORMAL;
		}
	}
	else
	{
		/*Nothing*/;
	}
	
	
	
	
}



