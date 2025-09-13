#include "systask.h"

static systask_queue_t systask;


bool systask_create(systask_t *task)
{
	if(systask.task_num >= SYSTASK_MAX_NUM)
	{
		return false;
	}
	
	memcpy(systask.task[systask.task_num].taskName,task->taskName,strlen(task->taskName));
	systask.task[systask.task_num].func 		= task->func;
	systask.task[systask.task_num].state 		= task->state;
	systask.task[systask.task_num].timeSlice 	= task->timeSlice;
	systask.task[systask.task_num].reload 		= task->reload;
	systask.task[systask.task_num].param		= task->param;
	systask.task[systask.task_num].cycle		= task->cycle;
	
	systask.task_num++;
	
	return true;
}


void systask_tick(void)
{
	for(int i=0; i<systask.task_num; i++)
	{
		if(systask.task[i].state == TASK_SUSPENDED)
		{
			continue;
		}
		
		if(systask.task[i].timeSlice > 0)
		{
			systask.task[i].timeSlice--;
		}
		else
		{
			if(systask.task[i].cycle == true)
			{
				systask.task[i].state = TASK_READY;
				systask.task[i].timeSlice = systask.task[i].reload;
			}
		}
	}	
}

void systask_scheduler(void)
{
	for(int i=0;i<systask.task_num;i++)
	{
		if(systask.task[i].state == TASK_READY)
		{
			systask.task[i].func(systask.task[i].param);
			systask.task[i].state = TASK_IDLE;
		}
		else
		{
			continue;
		}
	}
}

systask_t *systask_find(char *name)
{
	for(int i=0;i<systask.task_num;i++)
	{
		if(0 == strncmp(name,systask.task[i].taskName,strlen(name)))
		{
			return &systask.task[i];
		}
		else
		{
			continue;
		}
	}
	
	return NULL;
}

void systask_suspend(systask_t *task)
{
	if(task->state == TASK_SUSPENDED)
	{
		return;
	}
	
	task->state = TASK_SUSPENDED;
}

void systask_resume(systask_t *task)
{
	if(task->state != TASK_SUSPENDED)
	{
		return;
	}
	
	task->state = TASK_IDLE;
}
