#ifndef __CAN_H__
#define __CAN_H__


#include "system.h"

#include "composite_detector.h"





#pragma pack(1)
typedef struct
{
	composite_detector_flag_t  flag;
	composite_detector_alarm_t alarm;
	composite_detector_info_t  info;
	uint16_t				   temp_value;
	uint16_t                   co_value;
	uint8_t					   heart;	
}can_device_frame_first_t;

typedef struct
{
	composite_detector_flag_t  flag;
	uint16_t				   smk_light_value;
	uint16_t                   smk_electric_value;
	uint16_t				   reserve;
	uint8_t					   heart;	
}can_device_frame_second_t;
#pragma pack()

#define CAN_RX_TX_BUF_LEN		20

typedef struct
{
	can_receive_message_struct 	rx_buf[CAN_RX_TX_BUF_LEN];
	uint16_t 					pos;
	uint16_t					tail_pos;
}can_rx_fifo_t;

typedef struct
{
	can_trasnmit_message_struct tx_buf[CAN_RX_TX_BUF_LEN];
	uint16_t 					pos;
	uint16_t					tail_pos;
	
}can_tx_fifo_t;


typedef struct 
{
	uint32_t id;
	
	can_rx_fifo_t	rx_fifo;
	can_tx_fifo_t   tx_fifo;
}can_device_t;

extern can_device_t can_device;

void can_device_gpio_init(void);
void can_device_init(void);
void can_device_task_handler(void *param);

void can_device_rx_fifo_deal_handler(void *param);
void can_device_tx_fifo_deal_handler(void *param);

void can_device_push_log_info_to_tx_fifo(void *data);

#endif

