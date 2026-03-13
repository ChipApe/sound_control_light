#include "Hardware_Init.h"
#include "main.h"

/******************** IO配置函数 **************************/
// P54:LED  P10:LIGHT  P11:SOUND  P31:TXD  P30:POWER
void	GPIO_config(void)
{
	P5_MODE_OUT_PP(GPIO_Pin_4);					// P5.4 设置为推挽输出
	P1_MODE_IN_HIZ(GPIO_Pin_0 | GPIO_Pin_1);	// P1.0,P1.1 设置为高阻输入
	P3_MODE_OUT_PP(GPIO_Pin_0);					// P3.0 设置为推挽输出
	P3_MODE_IO_PU(GPIO_Pin_1);					// P3.1(RXD)设置为准双向口
}

/******************* ADC配置函数 *******************/
void	ADC_config(void)
{
	ADC_InitTypeDef		ADC_InitStructure;		//结构定义

	ADC_InitStructure.ADC_SMPduty   = 11;		//ADC 模拟信号采样时间控制, 0~31（注意： SMPDUTY 一定不能设置小于 10）
	ADC_InitStructure.ADC_CsSetup   = 0;		//ADC 通道选择时间控制 0(默认),1
	ADC_InitStructure.ADC_CsHold    = 1;		//ADC 通道选择保持时间控制 0,1(默认),2,3
	ADC_InitStructure.ADC_Speed     = ADC_SPEED_2X16T;		//设置 ADC 工作时钟频率	ADC_SPEED_2X1T~ADC_SPEED_2X16T
	ADC_InitStructure.ADC_AdjResult = ADC_RIGHT_JUSTIFIED;	//ADC结果调整,	ADC_LEFT_JUSTIFIED,ADC_RIGHT_JUSTIFIED
	ADC_Inilize(&ADC_InitStructure);			//初始化
	ADC_PowerControl(DISABLE);					//ADC电源开关, ENABLE或DISABLE
	NVIC_ADC_Init(DISABLE,Priority_0);			//中断使能, ENABLE/DISABLE; 优先级(低到高) Priority_0,Priority_1,Priority_2,Priority_3
}

/****************  RTC初始化函数 *****************/
RTC_InitTypeDef		RTC_InitStructure;
void	RTC_config(void)
{
	RTC_InitStructure.RTC_Clock  = RTC_IRC32KCR;	//RTC 时钟, RTC_IRC32KCR, RTC_X32KCR
	RTC_InitStructure.RTC_Enable = DISABLE;			//RTC功能使能,   ENABLE, DISABLE
	RTC_InitStructure.RTC_Year   = 26;					//RTC 年, 00~99, 对应2000~2099年
	RTC_InitStructure.RTC_Month  = 1;					//RTC 月, 01~12
	RTC_InitStructure.RTC_Day    = 1;					//RTC 日, 01~31
	RTC_InitStructure.RTC_Hour   = 00;					//RTC 时, 00~23
	RTC_InitStructure.RTC_Min    = 00;					//RTC 分, 00~59
	RTC_InitStructure.RTC_Sec    = 00;					//RTC 秒, 00~59
	RTC_InitStructure.RTC_Ssec   = 00;					//RTC 1/128秒, 00~127

	RTC_InitStructure.RTC_ALAHour= 00;					//RTC 闹钟时, 00~23
	RTC_InitStructure.RTC_ALAMin = 00;					//RTC 闹钟分, 00~59
	RTC_InitStructure.RTC_ALASec = 00;					//RTC 闹钟秒, 00~59
	RTC_InitStructure.RTC_ALASsec= 00;					//RTC 闹钟1/128秒, 00~127
	RTC_Inilize(&RTC_InitStructure);
	NVIC_RTC_Init(RTC_ALARM_INT ,Priority_0);			//中断使能, RTC_ALARM_INT/RTC_DAY_INT/RTC_HOUR_INT/RTC_MIN_INT/RTC_SEC_INT/RTC_SEC2_INT/RTC_SEC8_INT/RTC_SEC32_INT/DISABLE; 优先级(低到高) Priority_0,Priority_1,Priority_2,Priority_3
}

u8 RTC_Reconfig(u8 min, u8 sec, u8 ssec)
{
	INIYEAR		= 26;
	INIMONTH	= 1;
	INIDAY		= 1;
	INIHOUR		= 0;
	INIMIN		= 0;
	INISEC		= 0;
	INISSEC 	= 0;

	ALAHOUR		= 0;
	ALAMIN		= min;
	ALASEC		= sec;
	ALASSEC		= ssec;

	// 启动内部32K晶振
	IRC32KCR = 0x80;
	for(sys1.temp = 0; sys1.temp<5000; sys1.temp++) {
		if((IRC32KCR & 0x01) == 1) {	// 时钟已经稳定
			RTCCFG = 0x03;    // 选择内部32K时钟源，触发RTC寄存器初始化

			// 使能RTC
			RTCCR = 0x01;
			for(sys1.temp = 0; sys1.temp<5000; sys1.temp++) {
				if((RTCCFG & 0x01) == 0) {		// 初始化完成
					RTC_Interrupt(RTC_ALARM_INT);	// 使能闹钟中断
					return SUCCESS;
				}
			}
		}
	}
	
	return FAIL;
}

/***************  串口初始化函数 *****************/
void	UART_config(void)
{
	COMx_InitDefine		COMx_InitStructure;					//结构定义

	COMx_InitStructure.UART_Mode      = UART_8bit_BRTx;		//模式,   UART_ShiftRight,UART_8bit_BRTx,UART_9bit,UART_9bit_BRTx
	COMx_InitStructure.UART_BRT_Use   = BRT_Timer1;			//选择波特率发生器, BRT_Timer1, BRT_Timer2 (注意: 串口2固定使用BRT_Timer2, 所以不用选择)
	COMx_InitStructure.UART_BaudRate  = 115200ul;			//波特率,     110 ~ 115200
	COMx_InitStructure.UART_RxEnable  = DISABLE;			//接收允许,   ENABLE或DISABLE
	UART_Configuration(UART1, &COMx_InitStructure);			//初始化串口2 USART1,USART2,USART3,USART4
	NVIC_UART1_Init(DISABLE,Priority_0);					//中断使能, ENABLE/DISABLE; 优先级(低到高) Priority_0,Priority_1,Priority_2,Priority_3
	// UART1_SW(UART1_SW_P30_P31);								//通道切换，选择P3.0, P3.1引脚通信
}

