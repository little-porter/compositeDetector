#include "adc.h"


/************************************************
PWMÆµÂÊ10kHz
************************************************/

adc_device_t adc_device = {
	.rcu_adc_periph = RCU_ADC0,
	.adc_periph     =ADC0,
};


void adc_device_dma_init(void);

void adc_device_timer_init(void)
{
	timer_oc_parameter_struct timer_ocintpara;
    timer_parameter_struct timer_initpara;
	
	rcu_periph_clock_enable(RCU_TIMER4);
    rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL4);

    timer_deinit(TIMER4);

    /* TIMER1 configuration */
    timer_initpara.prescaler         = 16799;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 49;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER4,&timer_initpara);

    /* CH1,CH2 and CH3 configuration in PWM mode */
    timer_ocintpara.ocpolarity  = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate = TIMER_CCX_ENABLE;
    timer_ocintpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.outputnstate = TIMER_CCXN_DISABLE;
    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    timer_channel_output_config(TIMER4,TIMER_CH_0,&timer_ocintpara);
    

    /* CH1 configuration in PWM mode1,duty cycle 25% */
    timer_channel_output_pulse_value_config(TIMER4,TIMER_CH_0,25);
    timer_channel_output_mode_config(TIMER4,TIMER_CH_0,TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER4,TIMER_CH_0,TIMER_OC_SHADOW_DISABLE);


    /* auto-reload preload enable */
    timer_auto_reload_shadow_enable(TIMER4);
	
	timer_channel_output_state_config(TIMER4,TIMER_CH_0,ENABLE);
    /* auto-reload preload enable */
	
//	nvic_irq_enable(TIMER4_IRQn,1,0);
//	timer_interrupt_enable(TIMER4,TIMER_INT_UP);
	
    timer_enable(TIMER4);
	
	
}


void TIMER4_IRQHandler(void)
{
	timer_interrupt_flag_clear(TIMER4,TIMER_INT_UP);
	
	if(SET == gpio_input_bit_get(GPIOC,GPIO_PIN_12))
	{
		
		gpio_bit_reset(GPIOC,GPIO_PIN_12);
	}
	else
	{
		gpio_bit_set(GPIOC,GPIO_PIN_12);
	}
	
	
	
}

void adc_device_init(adc_device_t *adc_dev)
{
	rcu_periph_clock_enable(adc_dev->rcu_adc_periph);
	adc_clock_config(ADC_ADCCK_PCLK2_DIV8);
	
	adc_deinit();
	
	adc_device_timer_init();
	adc_device_dma_init();
	
	/* ADC mode config */
    adc_sync_mode_config(ADC_SYNC_MODE_INDEPENDENT);
    /* ADC contineous function disable */
//    adc_special_function_config(adc_dev->adc_periph, ADC_CONTINUOUS_MODE, ENABLE);
    /* ADC scan mode disable */
    adc_special_function_config(adc_dev->adc_periph, ADC_SCAN_MODE, ENABLE);
    /* ADC data alignment config */
    adc_data_alignment_config(adc_dev->adc_periph, ADC_DATAALIGN_RIGHT);

    /* ADC channel length config */
    adc_channel_length_config(adc_dev->adc_periph, ADC_ROUTINE_CHANNEL, 2);
    /* ADC routine channel config */
    adc_routine_channel_config(adc_dev->adc_periph, 0, ADC_CHANNEL_14, ADC_SAMPLETIME_112);		//SMK
    adc_routine_channel_config(adc_dev->adc_periph, 1, ADC_CHANNEL_10, ADC_SAMPLETIME_480);		//co

    /* ADC trigger config */
    adc_external_trigger_source_config(adc_dev->adc_periph, ADC_ROUTINE_CHANNEL, ADC_EXTTRIG_ROUTINE_T4_CH0); 
    adc_external_trigger_config(adc_dev->adc_periph, ADC_ROUTINE_CHANNEL, EXTERNAL_TRIGGER_RISING);

	adc_end_of_conversion_config(adc_dev->adc_periph,ADC_EOC_SET_CONVERSION);
    /* ADC DMA function enable */
    adc_dma_request_after_last_enable(adc_dev->adc_periph);
    adc_dma_mode_enable(adc_dev->adc_periph);

    /* enable ADC interface */
    adc_enable(adc_dev->adc_periph);
    /* wait for ADC stability */
    delay_1ms(1);
	
    /* ADC calibration and reset calibration */
    adc_calibration_enable(adc_dev->adc_periph);

    /* enable ADC software trigger */
//    adc_software_trigger_enable(adc_dev->adc_periph, ADC_ROUTINE_CHANNEL);	
}


void adc_device_dma_init(void)
{
	rcu_periph_clock_enable(RCU_DMA1);
	
	 /* ADC_DMA_channel configuration */
    dma_single_data_parameter_struct dma_single_data_parameter;

    /* ADC DMA_channel configuration */
    dma_deinit(DMA1, DMA_CH0);

    /* initialize DMA single data mode */
    dma_single_data_parameter.periph_addr = (uint32_t)(&ADC_RDATA(ADC0));
    dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_single_data_parameter.memory0_addr = (uint32_t)(adc_device.adcbuf0);
    dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_16BIT;
    dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    dma_single_data_parameter.number = 10*2;
    dma_single_data_parameter.priority = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(DMA1, DMA_CH0, &dma_single_data_parameter);
	
	
	dma_memory_address_config(DMA1, DMA_CH0,DMA_MEMORY_1,(uint32_t)adc_device.adcbuf1);
    dma_channel_subperipheral_select(DMA1, DMA_CH0, DMA_SUBPERI0);
	
	dma_switch_buffer_mode_enable(DMA1, DMA_CH0,ENABLE);

    /* enable DMA circulation mode */
    dma_circulation_enable(DMA1, DMA_CH0);
	
	nvic_irq_enable(DMA1_Channel0_IRQn,1,0);
	dma_interrupt_enable(DMA1, DMA_CH0,DMA_INT_FTF);

    /* enable DMA channel */
    dma_channel_enable(DMA1, DMA_CH0);
	
	rcu_periph_clock_enable(RCU_GPIOC);
	
	gpio_mode_set(GPIOC,GPIO_MODE_ANALOG,GPIO_PUPD_NONE,GPIO_PIN_0);
	gpio_mode_set(GPIOC,GPIO_MODE_ANALOG,GPIO_PUPD_NONE,GPIO_PIN_4);
	
}

extern uint32_t  systime;
uint32_t t1,t2,t;

void adc_device_smk_value_deal(uint16_t *smk_buf,uint16_t smk_value)
{
	for(int i=0; i<60; i++)
	{
		if(i == 59)
		{
			smk_buf[i] = smk_value;
		}
		else
		{
			smk_buf[i] = smk_buf[i+1];
		}
	}
	
}



void DMA1_Channel0_IRQHandler(void)
{
	if(SET == dma_interrupt_flag_get(DMA1, DMA_CH0,DMA_INT_FLAG_FTF))
	{
		uint32_t temp_smk = 0,temp_co = 0;
		
		dma_interrupt_flag_clear(DMA1, DMA_CH0,DMA_INT_FLAG_FTF);
		
		
		if(adc_device.smk_pos <= 59)
		{
			adc_device.smk_pos++;
		}
//		adc_device.smk_pos %= SMK_BUF_LEN;
		
		if(DMA_MEMORY_0 == dma_using_memory_get(DMA1, DMA_CH0))
		{
			for(int i=0; i<ADC_BUF_LEN; i++)
			{
				temp_smk += adc_device.adcbuf0[i][0];
				temp_co  += adc_device.adcbuf0[i][1];
			}
		
//			adc_device.smk_value[adc_device.smk_pos++] = temp_smk/ADC_BUF_LEN;
			adc_device_smk_value_deal(adc_device.smk_value,temp_smk/ADC_BUF_LEN);
			adc_device.co_value[adc_device.co_pos++] = temp_co/ADC_BUF_LEN;
			adc_device.co = temp_co/ADC_BUF_LEN;
			adc_device.co_pos %= CO_BUF_LEN;
			memset(adc_device.adcbuf0,0,ADC_BUF_LEN);
			t1 = systime;
		}
		else
		{
			for(int i=0; i<ADC_BUF_LEN; i++)
			{
				temp_smk += adc_device.adcbuf1[i][0];
				temp_co  += adc_device.adcbuf1[i][1];
			}
		
//			adc_device.smk_value[adc_device.smk_pos++] = temp_smk/ADC_BUF_LEN;	
			adc_device_smk_value_deal(adc_device.smk_value,temp_smk/ADC_BUF_LEN);
			adc_device.co_value[adc_device.co_pos++] = temp_co/ADC_BUF_LEN;
			adc_device.co = temp_co/ADC_BUF_LEN;
			adc_device.co_pos %= CO_BUF_LEN;
			memset(adc_device.adcbuf1,0,ADC_BUF_LEN);
			t2 =systime;
			t = t2-t1;
		}	
	}
	
}






