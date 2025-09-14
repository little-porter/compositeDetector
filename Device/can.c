#include "can.h"

#define CAN_BAUDRATE 50

#define CANx	CAN0

can_device_frame_first_t first_frame;
can_device_frame_second_t second_frame;

can_device_t can_device;

void can_device_tx_msg_in_init(void *param);
void TIMER2_IRQHandler(void)
{
	if(timer_interrupt_flag_get(TIMER2,TIMER_INT_UP))
	{
		timer_interrupt_flag_clear(TIMER2,TIMER_INT_UP);
	
		can_device_tx_msg_in_init(&can_device);
	}
	
}

void can_device_timer_init(void)
{
    timer_parameter_struct timer_initpara;
	
	rcu_periph_clock_enable(RCU_TIMER2);
    rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL4);

    timer_deinit(TIMER2);

    /* TIMER1 configuration */
    timer_initpara.prescaler         = 16799;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 4999;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER2,&timer_initpara);

    
    /* auto-reload preload enable */
    timer_auto_reload_shadow_enable(TIMER2);
	
	
	nvic_irq_enable(TIMER2_IRQn,1,0);
	timer_interrupt_enable(TIMER2,TIMER_INT_UP);
	
    timer_disable(TIMER2);
	
}

void can_device_init(void)
{
	rcu_periph_clock_enable(RCU_CAN0);
	rcu_periph_clock_enable(RCU_CAN1);
	
	can_device_gpio_init();
	
	can_parameter_struct            can_parameter;
    can_filter_parameter_struct     can_filter;
    can_struct_para_init(CAN_INIT_STRUCT, &can_parameter);
    can_struct_para_init(CAN_FILTER_STRUCT, &can_filter);
    /* initialize CAN register */
    can_deinit(CANx);
	can_deinit(CAN1);
    
    /* initialize CAN parameters */
    can_parameter.time_triggered 		= DISABLE;
    can_parameter.auto_bus_off_recovery = ENABLE;
    can_parameter.auto_wake_up 			= DISABLE;
    can_parameter.auto_retrans 			= ENABLE;
    can_parameter.rec_fifo_overwrite 	= ENABLE;
    can_parameter.trans_fifo_order 		= DISABLE;
    can_parameter.working_mode 			= CAN_NORMAL_MODE;
    can_parameter.resync_jump_width 	= CAN_BT_SJW_1TQ;
    can_parameter.time_segment_1 		= CAN_BT_BS1_9TQ;
    can_parameter.time_segment_2 		= CAN_BT_BS2_4TQ;
    
    /* 1MBps */
#if CAN_BAUDRATE == 1000
    can_parameter.prescaler = 5;
    /* 500KBps */
#elif CAN_BAUDRATE == 500
    can_parameter.prescaler = 6;
    /* 250KBps */
#elif CAN_BAUDRATE == 250
    can_parameter.prescaler = 20;
    /* 125KBps */
#elif CAN_BAUDRATE == 125
    can_parameter.prescaler = 40;
    /* 100KBps */
#elif  CAN_BAUDRATE == 100
    can_parameter.prescaler = 50;
    /* 50KBps */
#elif  CAN_BAUDRATE == 50
    can_parameter.prescaler = 60;
    /* 20KBps */
#elif  CAN_BAUDRATE == 20
    can_parameter.prescaler = 250;
#else
    #error "please select list can baudrate in private defines in main.c "
#endif  

    can_init(CAN1, &can_parameter);
    /* initialize filter */ 

    can_filter.filter_mode 			= CAN_FILTERMODE_MASK;
    can_filter.filter_bits 			= CAN_FILTERBITS_32BIT;
    can_filter.filter_list_high 	= 0x0000;
    can_filter.filter_list_low 		= 0x0000;
    can_filter.filter_mask_high 	= 0x0000;
    can_filter.filter_mask_low 		= 0x0000;
//	can_filter.filter_mask_high 	= 0xFFFF;
//    can_filter.filter_mask_low 		= 0xFFFF;
//    can_filter.filter_list_high 	= 0;
//    can_filter.filter_list_low 		= 0;
//    can_filter.filter_mask_high 	= 0;
//    can_filter.filter_mask_low 		= 0;
    can_filter.filter_enable 		= ENABLE;
    
//    can_filter_init(&can_filter);
	
	
	can_filter.filter_number		= 16;
	can_filter.filter_fifo_number 	= CAN_FIFO0;
	can_filter_init(&can_filter);
	 /* configure CAN1 NVIC */
//    NVIC_SetPriority(CAN1_RX0_IRQn,0);
	nvic_irq_enable(CAN0_RX1_IRQn,1,0);
	nvic_irq_enable(CAN1_RX0_IRQn,1,0);
	
//	can_interrupt_enable(CANx, CAN_INT_RFNE1);	
	can_interrupt_enable(CAN1, CAN_INT_RFNE0);
	
	can_device_timer_init();
}

void can_device_gpio_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOB);
    
    /* configure CAN1 GPIO */
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_12);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12);
    gpio_af_set(GPIOB, GPIO_AF_9, GPIO_PIN_12);
    
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_13);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_13);
    gpio_af_set(GPIOB, GPIO_AF_9, GPIO_PIN_13);
}


void can_device_push_to_tx_fifo(can_device_t *can_dev,can_trasnmit_message_struct *tx_msg)
{
	memcpy(&can_dev->tx_fifo.tx_buf[can_dev->tx_fifo.tail_pos++],tx_msg,sizeof(can_trasnmit_message_struct));
	
	can_dev->tx_fifo.tail_pos %= CAN_RX_TX_BUF_LEN;
}

void can_device_push_log_info_to_tx_fifo(void *data)
{
	uint8_t *tx_data = (uint8_t *)data;
	can_trasnmit_message_struct transmit_message;
	 /* initialize transmit message */
    transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= can_device.id;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
	memcpy(transmit_message.tx_data,tx_data,8);
	
	memcpy(&can_device.tx_fifo.tx_buf[can_device.tx_fifo.tail_pos++],&transmit_message,sizeof(can_trasnmit_message_struct));
	
	can_device.tx_fifo.tail_pos %= CAN_RX_TX_BUF_LEN;
}



void can_device_task_handler(void *param)
{
	can_trasnmit_message_struct transmit_message;
	 /* initialize transmit message */
    transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= can_device.id;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
    
	
	extern composite_detector_device_t detector_device;
	
	detector_device.flag.frame_num = DETECTOR_FRAME_FIRST;
	first_frame.flag = detector_device.flag;
	first_frame.alarm = detector_device.alarm;
	first_frame.info = detector_device.info;
	first_frame.temp_value = detector_device.temp_value;
	first_frame.co_value = detector_device.co_value;
	first_frame.heart++;
	
	memcpy(transmit_message.tx_data,&first_frame,sizeof(first_frame));
		
	 
	can_device_push_to_tx_fifo(&can_device,&transmit_message);
	 
	detector_device.flag.frame_num = DETECTOR_FRAME_SECOND;
	second_frame.flag = detector_device.flag;
	second_frame.smk_light_value = detector_device.smk_light;
	second_frame.heart++;
	 
	memcpy(transmit_message.tx_data,&second_frame,sizeof(second_frame));
	 
	can_device_push_to_tx_fifo(&can_device,&transmit_message);
}



void can_device_tx_fifo_deal_handler(void *param)
{
	can_device_t *can_dev = (can_device_t *)param;
	
	while(can_dev->tx_fifo.pos != can_dev->tx_fifo.tail_pos)
	{
		can_trasnmit_message_struct transmit_message;
		memset(&transmit_message,0,sizeof(transmit_message));
		memcpy(&transmit_message,&can_dev->tx_fifo.tx_buf[can_dev->tx_fifo.pos],sizeof(transmit_message));
		memset(&can_dev->tx_fifo.tx_buf[can_dev->tx_fifo.pos],0,sizeof(transmit_message));
		can_dev->tx_fifo.pos++;
		can_dev->tx_fifo.pos %= CAN_RX_TX_BUF_LEN;
		
		uint8_t transmit_mailbox  = can_message_transmit(CAN1, &transmit_message);
		uint16_t timeout = 0xFFFF;
		while((CAN_TRANSMIT_OK != can_transmit_states(CAN1, transmit_mailbox)) && (0 != timeout))
		{
			 timeout--;
		}	
	}
}

void can_device_tx_msg_in_init(void *param)
{
	can_device_task_handler(param);
	can_device_tx_fifo_deal_handler(param);
}


void CAN0_RX1_IRQHandler(void)
{
	
		/* check the receive message */
//		can_message_receive(CANx, CAN_FIFO1, &receive_message);
//		
//		if((0x7ab == receive_message.rx_sfid)&&(CAN_FF_STANDARD == receive_message.rx_ff)&&(8 == receive_message.rx_dlen)){
//	//        can1_receive_flag = SET; 
//		}else{
//	//        can1_error_flag = SET; 
//		}
}

void can_device_co_ratio_respond(can_device_t *can_dev,sys_run_info_t *run_info)
{
	can_trasnmit_message_struct transmit_message;
	transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= COMPOSITE_DETECTOR_CO_RESPOND_ID;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
	memcpy(transmit_message.tx_data,&run_info->co_k,8);
	
	can_device_push_to_tx_fifo(can_dev,&transmit_message);
}

void can_device_temp_ratio_respond(can_device_t *can_dev,sys_run_info_t *run_info)
{
	can_trasnmit_message_struct transmit_message;
	transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= COMPOSITE_DETECTOR_TEMP_RESPOND_ID;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
	memcpy(transmit_message.tx_data,&run_info->temp_k,8);
	
	can_device_push_to_tx_fifo(can_dev,&transmit_message);
}

void can_device_id_respond(can_device_t *can_dev,sys_run_info_t *run_info)
{
	can_trasnmit_message_struct transmit_message;
	transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= COMPOSITE_DETECTOR_RESPOND_ID_ID;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
	memcpy(transmit_message.tx_data,&run_info->id,4);
	
	can_device_push_to_tx_fifo(can_dev,&transmit_message);
}

void can_device_smk_pwm_respond(can_device_t *can_dev,sys_run_info_t *run_info)
{
	can_trasnmit_message_struct transmit_message;
	transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= COMPOSITE_DETECTOR_SMK_PWM_RESPOND_ID;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
	memcpy(transmit_message.tx_data,&run_info->id,4);
	memcpy(&transmit_message.tx_data[4],&run_info->pwm_value,2);
	
	can_device_push_to_tx_fifo(can_dev,&transmit_message);
}

void can_device_alarm_threshold_respond(can_device_t *can_dev,sys_alarm_threshold_t *sys_alarm)
{
	can_trasnmit_message_struct transmit_message;
	transmit_message.tx_sfid 	= 0x0000;
    transmit_message.tx_efid 	= COMPOSITE_DETECTOR_RESPOND_VALUE_ALARM_ID;
    transmit_message.tx_ft 		= CAN_FT_DATA;
    transmit_message.tx_ff 		= CAN_FF_EXTENDED;
    transmit_message.tx_dlen 	= 8;
	memcpy(transmit_message.tx_data,&can_dev->id,4);
	memcpy(&transmit_message.tx_data[4],&sys_alarm->ppm_high_value,2);
	transmit_message.tx_data[6] = (uint8_t)sys_alarm->temp_high_value;
	transmit_message.tx_data[7] = sys_alarm->temp_ratio.f_ratio*5;
	
	can_device_push_to_tx_fifo(can_dev,&transmit_message);
}


void can_device_rx_fifo_deal_handler(void *param)
{
	can_device_t *can_dev = (can_device_t *)param;
	
	extern sys_run_info_t run_info;
	uint32_t id;
	
	while(can_dev->rx_fifo.pos != can_dev->rx_fifo.tail_pos)
	{
		can_receive_message_struct receive_message;
		memset(&receive_message,0,sizeof(receive_message));
		memcpy(&receive_message,&can_dev->rx_fifo.rx_buf[can_dev->rx_fifo.pos],sizeof(receive_message));
		memset(&can_dev->rx_fifo.rx_buf[can_dev->rx_fifo.pos],0,sizeof(receive_message));
		can_dev->rx_fifo.pos++;
		can_dev->rx_fifo.pos %= CAN_RX_TX_BUF_LEN;
		
		if(CAN_FF_EXTENDED != receive_message.rx_ff || 8 != receive_message.rx_dlen) continue;
		
		switch(receive_message.rx_efid)
		{
			case COMPOSITE_DETECTOR_SET_ID_ID:
				if(receive_message.rx_data[0] == 0x01)
				{
					memcpy(&run_info.id,&receive_message.rx_data[1],4);
					
					composite_detector_device_id_update(&run_info);
					
					log_sys_run_info_write(&run_info);
					
					can_device_id_respond(can_dev,&run_info);
				}
				if(receive_message.rx_data[0] == 0x02)
				{
					can_device_id_respond(can_dev,&run_info);
				}
				break;
				
			case COMPOSITE_DETECTOR_SET_CO_K_ID:
					
			
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					memcpy(run_info.co_k.u8_ratio,&receive_message.rx_data[4],4);
					composite_detector_device_co_ratio_update(&run_info);
				
					log_sys_run_info_write(&run_info);
					can_device_co_ratio_respond(can_dev,&run_info);
				}
				
			
				break;
			case COMPOSITE_DETECTOR_SET_CO_B_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					memcpy(run_info.co_b.u8_ratio,&receive_message.rx_data[4],4);
					composite_detector_device_co_ratio_update(&run_info);
				
					log_sys_run_info_write(&run_info);
					can_device_co_ratio_respond(can_dev,&run_info);
				}
				
				break;
				
			case COMPOSITE_DETECTOR_SET_TEMP_K_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					memcpy(run_info.temp_k.u8_ratio,&receive_message.rx_data[4],4);
					composite_detector_device_temp_ratio_update(&run_info);
				
					log_sys_run_info_write(&run_info);
					can_device_temp_ratio_respond(can_dev,&run_info);
				}
				
				break;
			case COMPOSITE_DETECTOR_SET_TEMP_B_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					memcpy(run_info.temp_b.u8_ratio,&receive_message.rx_data[4],4);
					composite_detector_device_temp_ratio_update(&run_info);
				
					log_sys_run_info_write(&run_info);
					can_device_temp_ratio_respond(can_dev,&run_info);
				}
				
				break;
			case COMPOSITE_DETECTOR_GET_CO_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					can_device_co_ratio_respond(can_dev,&run_info);
				}
				break;
			case COMPOSITE_DETECTOR_GET_TEMP_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					can_device_temp_ratio_respond(can_dev,&run_info);
				}
				break;
			case COMPOSITE_DETECTOR_SET_SMK_PWM_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					memcpy(&run_info.pwm_value,&receive_message.rx_data[4],2);
					composite_detector_device_smk_pwm_update(&run_info);
				
					log_sys_run_info_write(&run_info);
					can_device_smk_pwm_respond(can_dev,&run_info);
				}
				break;
			case COMPOSITE_DETECTOR_GET_SMK_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					can_device_smk_pwm_respond(can_dev,&run_info);
				}
				break;
			case COMPOSITE_DETECTOR_SET_VALUE_ALARM_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					memcpy(&detector_device.alarm_threshold.ppm_high_value,&receive_message.rx_data[4],2);
					detector_device.alarm_threshold.temp_high_value = receive_message.rx_data[6];
					detector_device.alarm_threshold.temp_ratio.f_ratio = receive_message.rx_data[7]*1.0/5.0;
					
					log_sys_alarm_threshold_write(&detector_device.alarm_threshold);
					can_device_alarm_threshold_respond(can_dev,&detector_device.alarm_threshold);
				}
				break;
			case COMPOSITE_DETECTOR_GET_VALUE_ALARM_ID:
				memcpy(&id,receive_message.rx_data,4);
				if(id == can_dev->id)
				{
					can_device_alarm_threshold_respond(can_dev,&detector_device.alarm_threshold);
				}
				break;
			case COMPOSITE_DETECTOR_GET_INFO_ID:
				
				break;
				
			default:
				break;
		}
		
	}
	
	
}




void CAN1_RX0_IRQHandler(void)
{
	can_receive_message_struct receive_message;
	/* check the receive message */
	can_message_receive(CAN1, CAN_FIFO0, &receive_message);
	
	if((COMPOSITE_DETECTOR_SET_ID_ID == receive_message.rx_efid) || (COMPOSITE_DETECTOR_SET_CO_K_ID == receive_message.rx_efid) || (COMPOSITE_DETECTOR_SET_CO_B_ID == receive_message.rx_efid)
		|| (COMPOSITE_DETECTOR_SET_TEMP_K_ID == receive_message.rx_efid) || (COMPOSITE_DETECTOR_SET_TEMP_B_ID == receive_message.rx_efid)
		|| (COMPOSITE_DETECTOR_GET_CO_ID == receive_message.rx_efid) || (COMPOSITE_DETECTOR_GET_TEMP_ID == receive_message.rx_efid)
		|| (COMPOSITE_DETECTOR_SET_SMK_PWM_ID == receive_message.rx_efid) || (COMPOSITE_DETECTOR_GET_SMK_ID == receive_message.rx_efid)
		|| (COMPOSITE_DETECTOR_SET_VALUE_ALARM_ID == receive_message.rx_efid) || (COMPOSITE_DETECTOR_GET_VALUE_ALARM_ID == receive_message.rx_efid)
	    || (COMPOSITE_DETECTOR_GET_INFO_ID == receive_message.rx_efid))
	{
		memcpy(&can_device.rx_fifo.rx_buf[can_device.rx_fifo.tail_pos++],&receive_message,sizeof(receive_message));
		can_device.rx_fifo.tail_pos %= CAN_RX_TX_BUF_LEN;
	}
		
}
