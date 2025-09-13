#ifndef __ADC_H__
#define __ADC_H__


#include "system.h"

#define ADC_BUF_LEN		10
#define SMK_BUF_LEN		60
#define CO_BUF_LEN		60

typedef struct
{
	rcu_periph_enum rcu_adc_periph;
	uint32_t adc_periph;
	
	uint16_t adcbuf0[ADC_BUF_LEN][2];
	uint16_t adcbuf1[ADC_BUF_LEN][2];
	
	uint8_t  smk_pos;
	uint16_t smk_value[SMK_BUF_LEN];
	uint16_t co_value[CO_BUF_LEN];
	uint8_t  co_pos;
	uint16_t co;	
}adc_device_t;

extern adc_device_t adc_device;


void adc_device_init(adc_device_t *adc_dev);

#endif

