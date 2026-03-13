#ifndef		__CONFIG_H
#define		__CONFIG_H

//========================================================================
//                               主时钟定义
//========================================================================

#define MAIN_Fosc		22118400L	//定义主时钟
//#define MAIN_Fosc		12000000L	//定义主时钟
//#define MAIN_Fosc		11059200L	//定义主时钟
//#define MAIN_Fosc		 5529600L	//定义主时钟
//#define MAIN_Fosc		24000000L	//定义主时钟

//========================================================================
//                                头文件
//========================================================================

#include "type_def.h"
#include "STC8H.H"
#include <intrins.h>
#include <stdlib.h>
#include <stdio.h>

//========================================================================
//                             用户配置宏
//========================================================================
/* 是否启用UART */
#define USE_UART_DEBUG          (0)             // 0为禁用，1为启用

/* 亮度阈值 */
#define ADC_Brightness_1        (2850)      // 等级1（很亮）：大于此值会判断是否进行太阳能充电
#define ADC_Brightness_2        (900)      // 等级2（较亮）
#define ADC_Brightness_3        (600)       // 等级3：大于它表示较暗，小于它表示很暗

/* 充电亮度阈值（必须大于ADC_Brightness_1） */
#define     CHARGE_ON_BRIGHT_THRESSHOLD     (3100)  // 亮度大于此值就有可能开启太阳能充电
#define     CHARGE_OFF_BRIGHT_THRESSHOLD    (3050)  // 亮度小于此值就肯定会停止太阳能充电

/* 充电电压阈值 */
#define CHARGE_ON_VIN_THRESHOLD     (4030)      // 锂电池输出电压小于此值就由可能开启太阳能充电，单位：1mV
#define CHARGE_OFF_VIN_THRESHOLD    (4095)      // 锂电池输出电压大于此值就肯定会停止太阳能充电，单位：1mV

/* 声音强度阈值 */
#define SOUND_THRESHOLD         (250)       // 采样得到的声音强度大于此值就表示需要开灯

/* 是否需要智能调整阈值 */
#define AUTO_ADJUST_SOUND_THRESHOLD     (0)
#if(AUTO_ADJUST_SOUND_THRESHOLD == 1)
#define SOUND_MIN_THRESHOLD             (280)       // 阈值下限
#define SOUND_MAX_THRESHOLD             (500)       // 阈值上限
#endif

/* LED时间相关 */
#define LED_OPEN_TIME           (5)              // LED点亮时长，单位：秒
#define LED_CLOSE_LOCK_TIME     (64)             // LED自锁保护时长，单位：1/128 秒

/* 待机时间长度 */
#if(USE_UART_DEBUG == 0)
#define SLEEP_BIG_BRIGHT        ((2<<8) + 0)      // 很亮时的待机时间（min<<8 + sec）
#define SLEEP_SMALL_BRIGHT      ((20<<8) + 0)      // 较亮时的待机时间（min<<8 + sec）
#define SLEEP_SMALL_DARK        ((2<<8) + 0)     // 较暗时的待机时间（min<<8 + sec）
#define SLEEP_BIG_DARK          ((0<<8) + 1)      // 很暗时的待机时间（sec<<8 + 1/128sec）
#else
#define SLEEP_BIG_BRIGHT        ((0<<8) + 3)      // 很亮时的待机时间（min<<8 + sec）
#define SLEEP_SMALL_BRIGHT      ((0<<8) + 2)      // 较亮时的待机时间（min<<8 + sec）
#define SLEEP_SMALL_DARK        ((0<<8) + 1)     // 较暗时的待机时间（min<<8 + sec）
#define SLEEP_BIG_DARK          ((0<<8) + 3)      // 很暗时的待机时间（sec<<8 + 1/128sec）
#endif


#endif
