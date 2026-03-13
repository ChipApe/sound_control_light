#ifndef __HARDWARE_INIT_H__
#define __HARDWARE_INIT_H__

#include	"config.h"
#include	"STC8G_H_ADC.h"
#include	"STC8G_H_GPIO.h"
#include	"STC8G_H_RTC.h"
#include	"STC8G_H_Delay.h"
#include	"STC8G_H_UART.h"
#include	"STC8G_H_NVIC.h"
#include	"STC8G_H_Switch.h"

void	GPIO_config(void);
void	ADC_config(void);
void	RTC_config(void);
u8      RTC_Reconfig(u8 min, u8 sec, u8 ssec);
void	UART_config(void);

#endif