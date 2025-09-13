#ifndef __SYSTASK_H__
#define __SYSTASK_H__

#include "system.h"

#define SYSTASK_MAX_NUM	20


typedef void (*taskFunc)(void *param);

// 任务状态
typedef enum {
    TASK_READY,      	// 任务就绪
    TASK_SUSPENDED,   	// 任务挂起
	TASK_IDLE,
}systask_state_t;


typedef struct
{
	char            taskName[10];
	taskFunc 		func;
	systask_state_t state;
	uint32_t		timeSlice;
	uint32_t        reload;
	bool			cycle;
	void            *param;	
}systask_t;


typedef struct
{
	systask_t task[SYSTASK_MAX_NUM];
	uint16_t  task_num;
}systask_queue_t;


bool systask_create(systask_t *task);
void systask_tick(void);
void systask_scheduler(void);


#endif
