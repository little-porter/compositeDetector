#include "si2c.h"


si2c_device_ops_t si2c_ops = {
	.start = si2c_device_start,
	.stop = si2c_devcie_stop,
	.write_data = si2c_device_write_byte,
	.read_data = sim_i2c_read_byte,
	.send_ack = si2c_device_send_ack,
	.recive_ack = si2c_device_recive_ack,
};


bool si2c_device_init(si2c_device_t *si2c_dev)
{
	if(si2c_dev == NULL)
	{
		return false;
	}
	
	rcu_periph_clock_enable(si2c_dev->scl.rcu_periph);
	rcu_periph_clock_enable(si2c_dev->sda.rcu_periph);
	
	gpio_mode_set(si2c_dev->scl.periph,GPIO_MODE_OUTPUT,GPIO_PUPD_PULLUP,si2c_dev->scl.pin);
	gpio_output_options_set(si2c_dev->scl.periph,GPIO_OTYPE_OD,GPIO_OSPEED_25MHZ,si2c_dev->scl.pin);
	
	gpio_mode_set(si2c_dev->sda.periph,GPIO_MODE_OUTPUT,GPIO_PUPD_PULLUP,si2c_dev->sda.pin);
	gpio_output_options_set(si2c_dev->sda.periph,GPIO_OTYPE_OD,GPIO_OSPEED_25MHZ,si2c_dev->sda.pin);
	
	return true;
}


static void si2c_device_delay(void) 
{
    // 简单的延时函数，用于提供必要的延迟以满足I2C时序要求
    for(volatile int i = 0; i < 100; i++); // 调整这个值以匹配你的时钟速度
	
}


static void si2c_device_sda_mode_set(sys_gpio_port_t *sda,uint32_t mode)
{
	gpio_mode_set(sda->periph,mode,GPIO_PUPD_PULLUP,sda->pin);
}



static void si2c_device_write_bit(si2c_device_t *si2c_dev,uint8_t bit)
{
	if(bit) 
	{
        gpio_bit_set(si2c_dev->sda.periph,si2c_dev->sda.pin);
    } 
	else 
	{
        gpio_bit_reset(si2c_dev->sda.periph,si2c_dev->sda.pin);
    }
	
    si2c_device_delay();
    gpio_bit_set(si2c_dev->scl.periph,si2c_dev->scl.pin);
    si2c_device_delay();
    gpio_bit_reset(si2c_dev->scl.periph,si2c_dev->scl.pin);
	
}

static uint8_t si2c_device_read_bit(si2c_device_t *si2c_dev)
{
	si2c_device_delay();
    gpio_bit_set(si2c_dev->scl.periph,si2c_dev->scl.pin);
    si2c_device_delay();
    uint8_t bit = gpio_input_bit_get(si2c_dev->sda.periph,si2c_dev->sda.pin);
    gpio_bit_reset(si2c_dev->scl.periph,si2c_dev->scl.pin);
    return bit;
}


void si2c_device_send_ack(si2c_device_t *si2c_dev,uint8_t ack) 
{
    // 将SDA设置为输出模式

    if(ack) {
        // 发送ACK
        gpio_bit_reset(si2c_dev->sda.periph,si2c_dev->sda.pin);
    } else {
        // 发送NACK
		gpio_bit_set(si2c_dev->sda.periph,si2c_dev->sda.pin);
    }
    si2c_device_delay();
    gpio_bit_set(si2c_dev->scl.periph,si2c_dev->scl.pin);
    si2c_device_delay();
    gpio_bit_reset(si2c_dev->scl.periph,si2c_dev->scl.pin);
	si2c_device_delay();
}

uint8_t si2c_device_recive_ack(si2c_device_t *si2c_dev) 
{
    uint8_t ack = 0;

//	gpio_bit_set(si2c_dev->sda.periph,si2c_dev->sda.pin);
    // 将SDA设置为输入模式
    si2c_device_sda_mode_set(&si2c_dev->sda,GPIO_MODE_INPUT);

    si2c_device_delay();
    gpio_bit_set(si2c_dev->scl.periph,si2c_dev->scl.pin);
    si2c_device_delay();

    // 如果SDA为低，则表示从机发送了ACK
    if(RESET == gpio_input_bit_get(si2c_dev->sda.periph,si2c_dev->sda.pin)) 
	{
        ack = 1; // ACK received
    }

    gpio_bit_reset(si2c_dev->scl.periph,si2c_dev->scl.pin);
	si2c_device_delay();
	si2c_device_sda_mode_set(&si2c_dev->sda,GPIO_MODE_OUTPUT);
	si2c_device_delay();
    return ack;
}

void  si2c_device_start(si2c_device_t *si2c_dev)
{
	// 设置SDA从高到低电平
    gpio_bit_reset(si2c_dev->sda.periph,si2c_dev->sda.pin);
    si2c_device_delay();
	// 设置SCL从高到低电平
    gpio_bit_reset(si2c_dev->scl.periph,si2c_dev->scl.pin);
	si2c_device_delay();
}

void  si2c_devcie_stop(si2c_device_t *si2c_dev)
{
	// 设置SDA从低到高电平，SCL保持高电平
    gpio_bit_reset(si2c_dev->sda.periph,si2c_dev->sda.pin);
    si2c_device_delay();
    gpio_bit_set(si2c_dev->scl.periph,si2c_dev->scl.pin);
    si2c_device_delay();
    gpio_bit_set(si2c_dev->sda.periph,si2c_dev->sda.pin);
	si2c_device_delay();
}

void si2c_device_write_byte(si2c_device_t *si2c_dev,uint8_t byte)
{
	for(uint8_t i = 0; i < 8; ++i) 
	{
        si2c_device_write_bit(si2c_dev,byte & 0x80);
        byte <<= 1;
    }
	
	//s发送完数据释放总线
	gpio_bit_set(si2c_dev->sda.periph,si2c_dev->sda.pin);
}

uint8_t sim_i2c_read_byte(si2c_device_t *si2c_dev)
{
	uint8_t byte = 0;
	si2c_device_sda_mode_set(&si2c_dev->sda,GPIO_MODE_INPUT);
    for(uint8_t i = 0; i < 8; ++i) {
        byte = (byte << 1) | si2c_device_read_bit(si2c_dev);
    }
	si2c_device_sda_mode_set(&si2c_dev->sda,GPIO_MODE_OUTPUT);
    return byte;
}




