#include "main.h"
#include "Hardware_Init.h"

/* **************	功能说明	****************
程序上电后首先进行软硬件的初始化，然后就进入主循环，
主循环中先是采样亮度，然后根据采样值判断亮度级别，如果是：
	1.大于 ADC_Brightness_1: （对应亮度状态为 BIG_BRIGHT）
		设置睡眠时间为 SLEEP_BIG_BRIGHT
		对锂电池输出电压进行采样，如果大于 CHARGE_ON_THRESHOLD 就开启充电，小于 CHARGE_OFF_THRESHOLD 就停止充电
	2.小于 ADC_Brightness_1，大于 ADC_Brightness_2：（对应亮度状态为 SMALL_BRIGHT）
		设置睡眠时间为 SLEEP_SMALL_BRIGHT
		当光照强度小于 CHARGE_BRIGHT_LOW_THRESSHOLD 时，就停止太阳能充电
	3.小于 ADC_Brightness_2，大于 ADC_Brightness_3：（对应亮度状态为 SMALL_DARK）
		设置睡眠时间为 SLEEP_SMALL_DARK
	4.小于 ADC_Brightness_3：（对应亮度状态为 BIG_DARK）
		设置睡眠时间为 SLEEP_BIG_DARK
		对外接声音强度进行检测，如果大于 SOUND_THRESHOLD 就点亮 LED，点亮时间为 LED_OPEN_TIME，如果点亮期间重新大于 SOUND_THRESHOLD，就重新计时
		
最后进入睡眠模式，等待 RTC 中断唤醒

！！注意事项：在烧录程序前（后），需要注意MCU的RXD不要被烧毁，具体步骤如下：
！！烧录程序前，必须先关闭电源开关，再连接上MCU的RXD，最后再进行烧录（否则可能会烧毁MCU的RXD、CH340的TXD）！！
！！烧录完成后，也必须先关闭电源开关，然后拔下CH340的TXD（MCU的RXD）线，最后再开始运行程序！！

***************************************** */



SYS_t sys1 = {0};		// 系统1

/******************** 软件系统初始化 **************************/
void SYS_Init(void)
{
	LED_CLOSE(sys1);
	STOP_CHARGE(sys1);

	sys1.bright_state 					= NONE;
	sys1.led_open_set_time				= LED_OPEN_TIME * 128 / ((SLEEP_BIG_DARK & 0xFF) + (SLEEP_BIG_DARK >> 8) * 128) * 2 / 3;	// 除以1.5是修正系数
	sys1.led_close_lock_time			= LED_CLOSE_LOCK_TIME / ((SLEEP_BIG_DARK & 0xFF) + (SLEEP_BIG_DARK >> 8) * 128) * 2 / 3;	// 除以1.5是修正系数
	sys1.led_close_time_count			= sys1.led_close_lock_time;
	sys1.charge_on_vin_threshold		= 1190 * 4096 / CHARGE_ON_VIN_THRESHOLD;		// 内部基准源电压为1.19V
	sys1.charge_off_vin_threshold		= 1190 * 4096 / CHARGE_OFF_VIN_THRESHOLD;
	sys1.charge_on_bright_threshold		= CHARGE_ON_BRIGHT_THRESSHOLD;
	sys1.charge_off_bright_threshold	= CHARGE_OFF_BRIGHT_THRESSHOLD;
	sys1.sound_led_threshold			= SOUND_THRESHOLD;
}

/******************** 主函数 **************************/
void main(void)
{
#if(AUTO_ADJUST_SOUND_THRESHOLD == 1)
	static u16 count = 0;
#endif

	// 系统启动前先先配置串口IO，并延迟10秒（保证安全烧录程序）
	P3_MODE_IO_PU(GPIO_Pin_0 | GPIO_Pin_1);
	for(sys1.temp = 0; sys1.temp<100; sys1.temp++) {
		delay_ms(100);
	}

	EAXSFR();		/* 扩展寄存器访问使能 */

	// 硬件外设初始化
	GPIO_config();
	ADC_config();
	RTC_config();
#if(USE_UART_DEBUG != 0)
	UART_config();
#endif

	// 软件系统初始化
	SYS_Init();

	// 内部高速 IRC 时钟，停振后被唤醒后起振，等待多少个时钟数后给 MCU 供应时钟
	IRCDB = 0x10;
	IAP_TPS = MAIN_Fosc / 1000000;

	// 主循环
	while(1)
	{
		EA = 0;					// 关闭全局中断
		ADC_CONTR |= 0x80;		// 打开ADC电源

		if(sys1.led_state == OFF) {		// led未被点亮
			if(sys1.led_close_time_count < sys1.led_close_lock_time) {	// 还处在状态锁定期间
				sys1.led_close_time_count++;
			} else {			// 可以正常更改亮度状态
				// 开始亮度的采样（非阻塞）
				Start_ADC(0);

				// 获取亮度采样结果
				for(sys1.temp = 0; sys1.temp<250; sys1.temp++) {
					if(ADC_CONTR & ADC_FLAG) {
						ADC_CONTR &= ~ADC_FLAG;
						sys1.adc_bright_result = ((u16)ADC_RES << 8) | ADC_RESL;
					}
				}
#if (USE_UART_DEBUG != 0)
				// sys1.adc_bright_result = 100;
#endif
			}
		}

		if(sys1.adc_bright_result > ADC_Brightness_1) {			// 很亮（大白天）
			if(sys1.bright_state != BIG_BRIGHT) {		// 刚刚切换到此状态
				sys1.bright_state = BIG_BRIGHT;
				LED_CLOSE(sys1);		// 熄灭LED

				// 获取睡眠时间
				sys1.sleep_time.min = (SLEEP_BIG_BRIGHT>>8) & 0xFF;
				sys1.sleep_time.sec = SLEEP_BIG_BRIGHT & 0xFF;
			}

			if(sys1.adc_bright_result >= sys1.charge_on_bright_threshold) {		// 太阳光够大
				// 开始锂电池电压的采样（非阻塞）
				Start_ADC(15);

				// 获取锂电池电压采样结果
				sys1.adc_vin_result = 0;
				for(sys1.temp = 0; sys1.temp<250; sys1.temp++) {
					if(ADC_CONTR & ADC_FLAG) {
						ADC_CONTR &= ~ADC_FLAG;
						sys1.adc_vin_result = ((u16)ADC_RES << 8) | ADC_RESL;
					}
				}

				if(sys1.adc_vin_result >= sys1.charge_on_vin_threshold) {			// 电压不足，需要充电
					START_CHARGE(sys1);		// 开启太阳能充电
				} else if(sys1.adc_vin_result < sys1.charge_off_vin_threshold) {	// 已经充够了
					STOP_CHARGE(sys1);		// 停止太阳能充电
				}
			} else if(sys1.adc_bright_result <= sys1.charge_off_bright_threshold) {	// 太阳光不够大
				STOP_CHARGE(sys1);		// 停止太阳能充电
			}
		} else if(sys1.adc_bright_result > ADC_Brightness_2) {	// 较亮
			if(sys1.bright_state != SMALL_BRIGHT) {		// 刚刚切换到此状态
				sys1.bright_state = SMALL_BRIGHT;
				LED_CLOSE(sys1);		// 熄灭LED
				STOP_CHARGE(sys1);		// 停止太阳能充电

				// 获取睡眠时间
				sys1.sleep_time.min = (SLEEP_SMALL_BRIGHT>>8) & 0xFF;
				sys1.sleep_time.sec = SLEEP_SMALL_BRIGHT & 0xFF;
			}

		} else if(sys1.adc_bright_result > ADC_Brightness_3) {	// 较暗（快要天黑、刚刚天亮）
			if(sys1.bright_state != SMALL_DARK) {		// 刚刚切换到此状态
				sys1.bright_state = SMALL_DARK;
				LED_CLOSE(sys1);		// 熄灭LED
				STOP_CHARGE(sys1);		// 停止太阳能充电

				// 获取睡眠时间
				sys1.sleep_time.min = (SLEEP_SMALL_DARK>>8) & 0xFF;
				sys1.sleep_time.sec = SLEEP_SMALL_DARK & 0xFF;
			}

		} else {											// 很暗（天黑）
			// 开始音量大小的采样（非阻塞）
			Start_ADC(1);

			if(sys1.bright_state != BIG_DARK) {			// 刚刚切换到此状态
				sys1.bright_state = BIG_DARK;
				STOP_CHARGE(sys1);		// 停止太阳能充电

				sys1.led_open_left_time = 0;		// 清零LED点亮剩余时间计数

#if(AUTO_ADJUST_SOUND_THRESHOLD == 1)
				sys1.sound_led_threshold = SOUND_THRESHOLD;
#endif

				// 获取睡眠时间
				sys1.sleep_time.sec = (SLEEP_BIG_DARK>>8) & 0xFF;
				sys1.sleep_time.ssec = SLEEP_BIG_DARK & 0xFF;
			}

			// 获取音量大小采样结果
			sys1.adc_sound_result = 0;
			for(sys1.temp = 0; sys1.temp<250; sys1.temp++) {
				if(ADC_CONTR & ADC_FLAG) {
					ADC_CONTR &= ~ADC_FLAG;
					sys1.adc_sound_result = ((u16)ADC_RES << 8) | ADC_RESL;
				}
			}

			if((sys1.adc_sound_result > sys1.sound_led_threshold)) {	// 有人来了
				LED_OPEN(sys1);		// 点亮LED
				sys1.led_close_time_count = 0;						// 清零自锁保护时间
				sys1.led_open_left_time = sys1.led_open_set_time;	// 设置LED点亮时间

#if(AUTO_ADJUST_SOUND_THRESHOLD == 1)
				if(sys1.sound_led_threshold >= SOUND_MAX_THRESHOLD) {
					sys1.sound_led_threshold = SOUND_MAX_THRESHOLD;
				} else {
					sys1.sound_led_threshold += 10;
				}
#endif
			} else if(sys1.led_open_left_time != 0) {		// 没人来但是时间还没到
				// LED_OPEN(sys1);		// 点亮LED
				sys1.led_open_left_time--;
			} else {										// 没人来而且时间已经到了
				LED_CLOSE(sys1);		// 熄灭LED

#if(AUTO_ADJUST_SOUND_THRESHOLD == 1)
				sys1.sound_led_threshold = SOUND_MAX_THRESHOLD;
				
				if(sys1.sound_led_threshold <= SOUND_MIN_THRESHOLD) {
					sys1.sound_led_threshold = SOUND_MIN_THRESHOLD;
				} else {
					if(count++ > 100) {
						sys1.sound_led_threshold -= 1;
						count = 0;
					}
				}
#endif
			}
		}

#if(USE_UART_DEBUG != 0)
		// 串口通信部分程序
		TX1_write2buff(sys1.bright_state + '0');
		TX1_write2buff(',');
		sys1.temp = sys1.adc_bright_result;
		TX1SendDec(sys1.temp);
		TX1_write2buff(',');
		sys1.temp = sys1.adc_sound_result;
		TX1SendDec(sys1.temp);
		TX1_write2buff(',');
		sys1.temp = sys1.adc_vin_result;
		TX1SendDec(sys1.temp);
		PrintString1("\r\n");     //串口输出回车换行符
		// delay_ms(20);
#endif

		ADC_CONTR &= 0x7f;		// 关闭ADC电源
		EA = 1;					// 使能全局中断

		// 重新配置RTC
		sys1.temp = RTC_Reconfig(sys1.sleep_time.min, sys1.sleep_time.sec, sys1.sleep_time.ssec);

		if(sys1.temp == SUCCESS) {		// RTC配置成功
#if(USE_UART_DEBUG != 0)
			// PrintString1("Enter Low Power Successfully\r\n");
#endif

			RTCIF &= ~0x80;
			NOP(5);
			// 进入睡眠模式/待机模式/掉电模式
			PCON = 0x02;
			NOP(10);

#if(USE_UART_DEBUG != 0)
			// PrintString1("Exit Low Power Mode\r\n");
#endif
		} else {						// RTC配置失败
#if(USE_UART_DEBUG != 0)
			PrintString1("Enter Low Power Failed\r\n");
#endif
		}
	}
}

//========================================================================
// 函数: RTC_ISR_Handler
// 描述: RTC中断函数.
// 参数: none.
// 返回: none.
//========================================================================
void RTC_ISR_Handler (void) interrupt 13	//RTC_VECTOR
{
	if(RTCIF & 0x80)    //闹钟中断
	{
		RTCIF &= ~0x80;
		// RTCCR = 0x00;     // 关闭RTC
		// RTC_Interrupt(0);
	}
}
