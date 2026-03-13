#ifndef __MAIN_H__
#define __MAIN_H__

#include "config.h"

typedef enum {
    NONE = 0,
    BIG_BRIGHT,
    SMALL_BRIGHT,
    SMALL_DARK,
    BIG_DARK
} Bright_State_Type;

typedef enum {
    OFF = 0,
    ON  = 1
} Control_Type;

typedef struct {
    u8 min, sec, ssec;
} TIME_t;
typedef TIME_t *pTIME;

typedef struct {
    Bright_State_Type   bright_state;               // 当前亮度状态
    TIME_t              sleep_time;                 // 睡眠时间

    u16                 charge_on_vin_threshold;    // 开启充电的电压阈值
    u16                 charge_off_vin_threshold;   // 停止充电的电压阈值

    u16                 charge_on_bright_threshold; // 开启充电的亮度阈值
    u16                 charge_off_bright_threshold;// 停止充电的亮度阈值

    u16                 sound_led_threshold;        // 开启led阈值

    Control_Type        charge_state;               // 为 ON 表示正在充电，为 OFF 表示没在充电
    Control_Type        led_state;                  // 为 ON 表示led已点亮，为 OFF 表示led未点亮

    volatile u16        led_open_left_time;         // led剩余点亮时间（单位为1/128s）
    u16                 led_open_set_time;          // 用户设置的led点亮时间（单位为1/128s）
    volatile u16        led_close_time_count;       // 
    u16                 led_close_lock_time;        // 

    // ADC采样结果
    u16                 adc_bright_result;
    u16                 adc_sound_result;
    u16                 adc_vin_result;

    volatile u16        temp;           // 用作临时变量
} SYS_t;
typedef SYS_t *pSYS;

extern SYS_t sys1;

/* 宏函数 */
// 获取时间值
// #define SET_RTC_TIME_SEC(time)      ALAMIN = (time).high_time; ALASEC = (time).low_time;
// #define SET_RTC_TIME_SSEC(time)     ALASEC = (time).high_time; ALASSEC = (time).low_time;

// 太阳能充电启停
#define START_CHARGE(sys)      P30 = 1; (sys).charge_state = ON;
#define STOP_CHARGE(sys)       P30 = 0; (sys).charge_state = OFF;

// LED亮灭控制
#define LED_OPEN(sys)          P54 = 0; (sys).led_state = ON;
#define LED_CLOSE(sys)         P54 = 1; (sys).led_state = OFF;

// 串口发送数字
#define TX1SendDec(x)	do{						\
            TX1_write2buff((x)/1000+'0');	    \
            (x)-=(x)/1000*1000;				    \
            TX1_write2buff((x)/100+'0');	    \
            (x)-=(x)/100*100;				    \
			TX1_write2buff((x)/10+'0');			\
			(x)-=(x)/10*10;						\
			TX1_write2buff((x)+'0');			\
		} while(0)

#endif
