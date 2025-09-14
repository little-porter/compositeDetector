#ifndef __LOG_H__
#define __LOG_H__

#include "system.h"


typedef struct
{
	uint32_t run_times;
	uint32_t hour;
	uint32_t minute;
	uint32_t second;
    uint32_t millisecond;	
}log_time_t;

typedef enum
{
	LOG_TYPE_ALARM = 0,
	LOG_TYPE_FAULT = 1,
}log_type_t;

typedef enum
{
	LOG_ALARM_TYPE_TEMP = 0,
	LOG_ALARM_TYPE_CO   = 1,
	LOG_ALARM_TYPE_SMK  = 2,
}log_alarm_type_t;

typedef enum
{
	LOG_FAULT_TYPE_TEMP = 0,
	LOG_FAULT_TYPE_CO   = 1,
	LOG_FAULT_TYPE_SMK  = 2,
}log_fault_type_t;


typedef struct
{
	log_alarm_type_t type;
	uint16_t		 value;	
}log_alarm_t;

typedef struct
{
	log_fault_type_t type;
	bool    		 state;
}log_fault_t;

typedef union
{
	log_alarm_t alarm;
	log_fault_t fault;
}log_payload_t;


typedef struct
{
	log_time_t time;
	log_type_t type;
	
	
	log_payload_t payload;
}log_info_t;




typedef struct
{
	uint32_t log_addr;
	uint32_t log_num;
}log_title_info_t;

extern log_title_info_t log_title;
extern log_info_t log_info;

void log_title_info_get(log_title_info_t *log_title);
int log_info_write(log_title_info_t *log_title,log_info_t *info);
void log_time_increment(log_time_t *log_time);
void log_run_times_read(log_time_t *log_time);
void log_sys_run_info_write(sys_run_info_t *sys_info);
void log_sys_run_info_read(sys_run_info_t *sys_info);



void log_temp_fault_write(void);
void log_temp_alarm_write(uint16_t value);
void log_co_fault_write(void);
void log_co_alarm_write(uint16_t value);
void log_smk_fault_write(void);
void log_smk_alarm_write(uint16_t value);


void log_sys_alarm_threshold_write(sys_alarm_threshold_t *sys_alarm);
void log_sys_alarm_threshold_read(sys_alarm_threshold_t *sys_alarm);


void log_info_size_get(void);

#endif

