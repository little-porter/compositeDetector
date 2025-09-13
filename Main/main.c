#include "main.h"


void system_task_create(void);


int main(void)
{
	systick_config();
	
	led_device_init(gp_led_device[LED_RUN]);
	led_device_init(gp_led_device[LED_ERR]);
	gp_led_device[LED_ERR]->state = LED_OFF;
	
	adc_device_init(&adc_device);
	
	
	
	composite_detector_device_init(&detector_device);
	
	can_device_init();
	
	composite_detector_device_selfcheck(&detector_device);
	

	
	system_task_create();
	
	log_info_size_get();
	
	
	while(1)
	{
		systask_scheduler();
		
		can_device_rx_fifo_deal_handler(&can_device);
		can_device_tx_fifo_deal_handler(&can_device);
	}
	
}


void system_task_create(void)
{
	//状态指示灯任务
	systask_t led_task = {
		.taskName 	= "ledTask",
		.func     	= led_task_handler,
		.state    	= TASK_READY,
		.timeSlice 	= 1000,
		.reload		= 1000,
		.cycle      = true,
		.param      = &gp_led_device,
	};
	
	systask_create(&led_task);
	
	//探测器检测任务
	systask_t detector_task = {
		.taskName 	= "deteTask",
		.func     	= composite_detector_device_task_handler,
		.state    	= TASK_READY,
		.timeSlice 	= 50,
		.reload		= 50,
		.cycle      = true,
		.param      = &detector_device,
	};
	
	systask_create(&detector_task);
	
	//CAN发送任务
	systask_t can_task = {
		.taskName 	= "canTask",
		.func     	= can_device_task_handler,
		.state    	= TASK_READY,
		.timeSlice 	= 500,
		.reload		= 500,
		.cycle      = true,
		.param      = NULL,	
	};
	
	systask_create(&can_task);
}










