#include "log.h"
#include "temperature_sensor.h"
#include "co_sensor.h"
#include "can.h"

#define  FLASH_BASE_ADDR 0x08000000  // Flash基地址


#define  FLASH_USER_INFO_TITLE_ADDR	  0x08100000
#define  FLASH_USER_INFO_TITLE_SIZE   0x4000
#define  FLASH_USER_INFO_TITLE_NUM	  1

#define  FLASH_USER_INFO_START_ADDR   0x08120000
#define  FLASH_USER_INFO_START_SIZE	  0x20000
#define  FLASH_USER_INFO_START_NUM	  7

#define  FLASH_USER_RUN_TIMES_ADDR	  0x08104000
#define  FLASH_USER_RUN_TIMES_SIZE	  0x4000
#define  FLASH_USER_RUN_TIMES_NUM	  1

#define  FLASH_USER_RUN_INFO_ADDR	  0x08108000
#define  FLASH_USER_RUN_INFO_SIZE	  0x4000
#define  FLASH_USER_RUN_INFO_NUM	  1

#define  FLASH_USER_ALARM_THRESHOLD_ADDR	  0x0810C000
#define  FLASH_USER_ALARM_THRESHOLD_SIZE	  0x4000
#define  FLASH_USER_ALARM_THRESHOLD_NUM	  1


log_title_info_t log_title;

log_info_t log_info = {
	.time.run_times = 1,
	.time.hour = 0,
	.time.minute = 0,
	.time.second = 0,
	
	.type = LOG_TYPE_FAULT,
	
	.payload.fault.type = LOG_FAULT_TYPE_TEMP,
	.payload.fault.state = true,
};

//信息发送标志
uint8_t log_info_send_flag = 0;
//发送计数
uint32_t log_send_cnt = 0;





int flash_get_sector(uint32_t address) 
{
    // 检查地址是否在有效范围内
    if (address < FLASH_BASE_ADDR || address > 0x082FFFFF) {
        return -1;  // 地址无效
    }

    // 根据地址范围确定扇区号
    if (address < 0x08004000) return CTL_SECTOR_NUMBER_0;  // 扇区0
    if (address < 0x08008000) return CTL_SECTOR_NUMBER_1;  // 扇区1
    if (address < 0x0800C000) return CTL_SECTOR_NUMBER_2;  // 扇区2
    if (address < 0x08010000) return CTL_SECTOR_NUMBER_3;  // 扇区3
    if (address < 0x08020000) return CTL_SECTOR_NUMBER_4;  // 扇区4
    if (address < 0x08040000) return CTL_SECTOR_NUMBER_5;  // 扇区5
    if (address < 0x08060000) return CTL_SECTOR_NUMBER_6;  // 扇区6
    if (address < 0x08080000) return CTL_SECTOR_NUMBER_7;  // 扇区7
    if (address < 0x080A0000) return CTL_SECTOR_NUMBER_8;  // 扇区8
    if (address < 0x080C0000) return CTL_SECTOR_NUMBER_9;  // 扇区9
    if (address < 0x080E0000) return CTL_SECTOR_NUMBER_10; // 扇区10
	if (address < 0x08100000) return CTL_SECTOR_NUMBER_11; // 扇区11
	if (address < 0x08104000) return CTL_SECTOR_NUMBER_12; // 扇区12
	if (address < 0x08108000) return CTL_SECTOR_NUMBER_13; // 扇区13
	if (address < 0x0810C000) return CTL_SECTOR_NUMBER_14; // 扇区14
	if (address < 0x08110000) return CTL_SECTOR_NUMBER_15; // 扇区15
	if (address < 0x08120000) return CTL_SECTOR_NUMBER_16; // 扇区16
	if (address < 0x08140000) return CTL_SECTOR_NUMBER_17; // 扇区17
	if (address < 0x08160000) return CTL_SECTOR_NUMBER_18; // 扇区18
	if (address < 0x08180000) return CTL_SECTOR_NUMBER_19; // 扇区19
	if (address < 0x081A0000) return CTL_SECTOR_NUMBER_20; // 扇区20
	if (address < 0x081C0000) return CTL_SECTOR_NUMBER_21; // 扇区21
	if (address < 0x081E0000) return CTL_SECTOR_NUMBER_22; // 扇区22
	if (address < 0x08200000) return CTL_SECTOR_NUMBER_23; // 扇区23
	if (address < 0x08240000) return CTL_SECTOR_NUMBER_24; // 扇区24
	if (address < 0x08280000) return CTL_SECTOR_NUMBER_25; // 扇区25
	if (address < 0x082C0000) return CTL_SECTOR_NUMBER_26; // 扇区26
//	if (address < 0x080E0000) return 10; // 扇区27
    return CTL_SECTOR_NUMBER_27;                           // 扇区27
}



/**
 * @brief  解锁Flash
 */
void flash_unlock(void) 
{
    fmc_unlock();  // 解锁Flash
}

/**
 * @brief  锁定Flash
 */
void flash_lock(void) 
{
    fmc_lock();  // 锁定Flash
}

/**
 * @brief  擦除指定扇区
 * @param  sector: 要擦除的扇区地址
 * @return 成功返回0，失败返回-1
 */
int flash_erase_sector(uint32_t sector) 
{
    fmc_state_enum status;

    // 擦除页
    status = fmc_sector_erase(sector);
    if (status != FMC_READY) 
	{
        return -1;
    }

    return 0;
}

/**
 * @brief  写入数据到Flash
 * @param  address: 写入的目标地址
 * @param  data: 要写入的数据
 * @param  length: 数据长度（字节）
 * @return 成功返回0，失败返回-1
 */
int flash_write_word(uint32_t address, uint32_t *data, uint32_t length) 
{
    fmc_state_enum status;
    uint32_t i;

    // 写入数据
    for (i = 0; i < length / 4; i++) 	 // 每次写入一个Word（4字节）
	{ 
        status = fmc_word_program(address + i * 4, data[i]);
        if (status != FMC_READY) {
            return -1;
        }
    }

    return 0;
}


int flash_write_byte(uint32_t address, uint8_t *data, uint32_t length) 
{
    fmc_state_enum status;
    uint32_t i;

    // 写入数据
    for (i = 0; i < length; i++) 
	{ 
        status = fmc_byte_program(address + i, data[i]);
        if (status != FMC_READY) {
            return -1;
        }
    }

    return 0;
}
/**
 * @brief  从Flash读取数据
 * @param  address: 读取的起始地址
 * @param  data: 存储读取数据的缓冲区
 * @param  length: 数据长度（字节）
 */
void flash_read(uint32_t address, uint32_t *data, uint32_t length) {
    uint32_t i;

    for (i = 0; i < length / 4; i++) {  // 每次读取一个Word（4字节）
        data[i] = *(uint32_t *)(address + i * 4);
    }
}


void log_title_info_get(log_title_info_t *log_title)
{
	flash_unlock();  // 解锁Flash
	
	flash_read(FLASH_USER_INFO_TITLE_ADDR,(uint32_t *)log_title,sizeof(log_title_info_t));
	
	if(log_title->log_addr == 0xFFFFFFFF)
	{
		log_title->log_addr = FLASH_USER_INFO_START_ADDR;
		log_title->log_num = 0;
		
		int sector = -1;
		
		sector = flash_get_sector(FLASH_USER_INFO_TITLE_ADDR);
		
		if(sector == -1)
	    { 
			flash_lock();
			return;
		}
		
		flash_erase_sector(sector);
		flash_write_byte(FLASH_USER_INFO_TITLE_ADDR,(uint8_t *)log_title,sizeof(log_title_info_t));
	}
	
	flash_lock();
}

int log_title_info_write(log_title_info_t *log_title)
{
	int ret = 0;
	
	flash_unlock();  // 解锁Flash
	
	int sector = -1;
		
	sector = flash_get_sector(FLASH_USER_INFO_TITLE_ADDR);
		
	if(sector == -1)
	{ 
		flash_lock();
		return -1;
	}
	
	flash_erase_sector(sector);
	ret = flash_write_byte(FLASH_USER_INFO_TITLE_ADDR,(uint8_t *)log_title,sizeof(log_title_info_t));
	
	flash_lock();
	
	return ret;
}

uint32_t log_info_size = 0,log_title_size = 0;
void log_info_size_get(void)
{
	log_info_size = sizeof(log_info_t);
	log_title_size = sizeof(log_title_info_t);
}

int log_info_get(uint32_t info_num,log_info_t *info)
{
	int ret = 0;
	flash_unlock();  // 解锁Flash
	
	uint32_t read_addr = FLASH_USER_INFO_START_ADDR + info_num*sizeof(log_info_t);
	
	flash_read(read_addr,(uint32_t *)info,sizeof(log_info_t));
	
	
	flash_lock();
	return ret;
}

int log_info_write(log_title_info_t *log_title,log_info_t *info)
{
	int ret = 0;
	
	flash_unlock();  // 解锁Flash
	
	if(log_title->log_addr > FLASH_USER_INFO_START_ADDR + FLASH_USER_INFO_START_SIZE*FLASH_USER_INFO_START_NUM)
	{
		log_title->log_addr = FLASH_USER_INFO_START_ADDR;
	}
	
	if((log_title->log_addr - FLASH_USER_INFO_START_ADDR)%FLASH_USER_INFO_START_SIZE == 0)
	{
		uint32_t sector = flash_get_sector(FLASH_USER_INFO_TITLE_ADDR);
		flash_erase_sector(sector);
	}
	else if((log_title->log_addr - FLASH_USER_INFO_START_ADDR)%FLASH_USER_INFO_START_SIZE < sizeof(log_info_t))
	{
		uint32_t sector = flash_get_sector(FLASH_USER_INFO_TITLE_ADDR+FLASH_USER_INFO_START_SIZE);
		flash_erase_sector(sector);
	}
	
	
	
	ret = flash_write_byte(log_title->log_addr,(uint8_t *)info,sizeof(log_info_t));
	
	if(ret == -1)
	{
		flash_lock();
		return ret;
	}
	
	log_title->log_addr += sizeof(log_info_t);
	log_title->log_num ++;
	
	flash_lock();  // 解锁Flash
	
	log_title_info_write(log_title);
	
	return ret;
}

void log_temp_fault_write(void)
{
	log_info.type = LOG_TYPE_FAULT;
	log_info.payload.fault.type = LOG_FAULT_TYPE_TEMP;
	log_info.payload.fault.state = true;
	
	log_info_write(&log_title,&log_info);
}

void log_temp_alarm_write(uint16_t value)
{
	log_info.type = LOG_TYPE_ALARM;
	log_info.payload.alarm.type = LOG_ALARM_TYPE_TEMP;
	log_info.payload.alarm.value = value;
	
	log_info_write(&log_title,&log_info);
}

void log_co_fault_write(void)
{
	log_info.type = LOG_TYPE_FAULT;
	log_info.payload.fault.type = LOG_FAULT_TYPE_CO;
	log_info.payload.fault.state = true;
	
	log_info_write(&log_title,&log_info);
}

void log_co_alarm_write(uint16_t value)
{
	log_info.type = LOG_TYPE_ALARM;
	log_info.payload.alarm.type = LOG_ALARM_TYPE_CO;
	log_info.payload.alarm.value = value;
	
	log_info_write(&log_title,&log_info);
}

void log_smk_fault_write(void)
{
	log_info.type = LOG_TYPE_FAULT;
	log_info.payload.fault.type = LOG_FAULT_TYPE_SMK;
	log_info.payload.fault.state = true;
	
	log_info_write(&log_title,&log_info);
}

void log_smk_alarm_write(uint16_t value)
{
	log_info.type = LOG_TYPE_ALARM;
	log_info.payload.alarm.type = LOG_ALARM_TYPE_SMK;
	log_info.payload.alarm.value = value;
	
	log_info_write(&log_title,&log_info);
}



void log_time_increment(log_time_t *log_time)
{
	log_time->millisecond++;
	if(log_time->millisecond >= 1000)
	{
		log_time->millisecond = 0;
		log_time->second++;
	}
	
	if(log_time->second >= 60)
	{
		log_time->second = 0;
		log_time->minute++;
	}
	
	if(log_time->minute >= 60)
	{
		log_time->minute = 0;
		log_time->hour++;
	}
}

void log_run_times_read(log_time_t *log_time)
{
	flash_unlock();  // 解锁Flash
	flash_read(FLASH_USER_RUN_TIMES_ADDR,(uint32_t *)&log_time->run_times,sizeof(uint32_t));
	
	if(log_time->run_times == 0xFFFFFFFF)
	{
		log_time->run_times = 1;
	}
	else
	{
		log_time->run_times++;
	}
	
	uint32_t sector = flash_get_sector(FLASH_USER_RUN_TIMES_ADDR);
	flash_erase_sector(sector);
	flash_write_byte(FLASH_USER_RUN_TIMES_ADDR,(uint8_t *)&log_time->run_times,sizeof(uint32_t));
	
	flash_lock();
	
}

void log_sys_run_info_write(sys_run_info_t *sys_info)
{
	flash_unlock();  // 解锁Flash
	
	uint32_t sector = flash_get_sector(FLASH_USER_RUN_INFO_ADDR);
	flash_erase_sector(sector);
	flash_write_byte(FLASH_USER_RUN_INFO_ADDR,(uint8_t *)sys_info,sizeof(sys_run_info_t));
	
	flash_lock();
}


void log_sys_run_info_read(sys_run_info_t *sys_info)
{
	flash_unlock();  // 解锁Flash
	flash_read(FLASH_USER_RUN_INFO_ADDR,(uint32_t *)sys_info,sizeof(sys_run_info_t));
	
	if(sys_info->id == 0xFFFFFFFF || sys_info->id == 0x00000000)
	{
		sys_info->id = COMPOSITE_DETECTOR_DEFAULT_ID;
	}
	else
	{
		/*Nothing*/;
	}
	
	if(sys_info->co_k.u32_ratio == 0xFFFFFFFF || sys_info->co_k.u32_ratio == 0x00000000)
	{
		
		sys_info->co_k.f_ratio = 1.0;
	}
	else
	{
		/*Nothing*/;
	}
	
	if(sys_info->co_b.u32_ratio == 0xFFFFFFFF || sys_info->co_b.u32_ratio == 0x00000000)
	{
		
		sys_info->co_b.f_ratio = 1.0;
	}
	else
	{
		/*Nothing*/;
	}
	
	if(sys_info->temp_k.u32_ratio == 0xFFFFFFFF || sys_info->temp_k.u32_ratio == 0x00000000)
	{
		
		sys_info->temp_k.f_ratio = 1.0;
	}
	else
	{
		/*Nothing*/;
	}
	
	if(sys_info->temp_b.u32_ratio == 0xFFFFFFFF || sys_info->temp_b.u32_ratio == 0x00000000)
	{
		
		sys_info->temp_b.f_ratio = 0.0;
	}
	else
	{
		/*Nothing*/;
	}
	
	if(sys_info->pwm_value == 0xFFFF || sys_info->pwm_value == 0x0000)
	{
		sys_info->pwm_value = 50;
	}
	else
	{
		/*Nothing*/;
	}
	
	flash_lock();
}


void log_sys_alarm_threshold_write(sys_alarm_threshold_t *sys_alarm)
{
	flash_unlock();  // 解锁Flash
	
	uint32_t sector = flash_get_sector(FLASH_USER_ALARM_THRESHOLD_ADDR);
	flash_erase_sector(sector);
	flash_write_byte(FLASH_USER_ALARM_THRESHOLD_ADDR,(uint8_t *)sys_alarm,sizeof(sys_alarm_threshold_t));
	
	flash_lock();
}

void log_sys_alarm_threshold_read(sys_alarm_threshold_t *sys_alarm)
{
	flash_unlock();  // 解锁Flash
	flash_read(FLASH_USER_ALARM_THRESHOLD_ADDR,(uint32_t *)sys_alarm,sizeof(sys_alarm_threshold_t));
	
	if(sys_alarm->temp_high_value == 0xFFFF || sys_alarm->temp_high_value == 0x0000)
	{
		sys_alarm->temp_high_value = TEMPERATURE_HIGH_VALUE;
	}
	else
	{
		/*Nothing*/;
	}
	
	if(sys_alarm->temp_ratio.u32_ratio == 0xFFFFFFFF || sys_alarm->temp_ratio.u32_ratio == 0x00000000)
	{
		
		sys_alarm->temp_ratio.f_ratio = TEMPERATURE_RATIO;
	}
	else
	{
		/*Nothing*/;
	}
	
	if(sys_alarm->ppm_high_value == 0xFFFF || sys_alarm->ppm_high_value == 0x0000)
	{
		
		sys_alarm->ppm_high_value = CO_HIGH_VALUE;
	}
	else
	{
		/*Nothing*/;
	}
	
	
	flash_lock();
}


void log_info_send_one_msg(void)
{
	uint8_t data[8] = {0};
	uint8_t *pdata = NULL;
	log_info_t info;
	//获取记录信息
	log_info_get(log_title.log_num,&info);
	
	//发送记录信息
	pdata = (uint8_t *)&info;
	data[0] = 0x01;
	for(int i=0; i<sizeof(log_info_t)/7; i++){
		memcpy(&data[1],pdata,7);
		can_device_push_log_info_to_tx_fifo(data);
		pdata += 7;
	}
	log_send_cnt++;
	if(log_send_cnt >= log_title.log_num){
		log_info_send_flag = 0;
		//发送结束消息
		data[0] = 0x02;
		can_device_push_log_info_to_tx_fifo(data);
	}
}


void log_info_send_task(void)
{
	static uint8_t process = 0;
	uint8_t data[8] = {0};
	if(log_info_send_flag == 1){	//进行消息发送
		if(0 == process){
			can_device_push_log_info_to_tx_fifo(data);
			process = 1;
		}else if(1 == process){
			log_info_send_one_msg();
		}else{;}
	}else{
		log_send_cnt = 0;
		process = 0;
	}
	
	
	
	
}


