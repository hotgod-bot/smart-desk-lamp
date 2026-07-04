/******************************************************************************
  * @file    Buzzer.c
  * @brief   蜂鸣器驱动（PB15，GPIO 推挽输出）
  * @author  杰哥（智能台灯项目）
  * @date    2026-06-11
  * 
  * @硬件连接：
  *   PB15 (GPIO_Output) ───→ 蜂鸣器驱动电路（PNP 三极管或 P-MOS）
  *   
  * @驱动原理（低电平触发）：
  *   蜂鸣器模块通常是"低电平触发"：
  *   - PB15 输出低电平（0V） → 三极管导通 → 蜂鸣器响
  *   - PB15 输出高电平（3.3V） → 三极管截止 → 蜂鸣器不响
  *   
  * @蜂鸣器类型：
  *   - 有源蜂鸣器：给电平就响，音调固定（本项目使用）
  *   - 无源蜂鸣器：需要 PWM 驱动，改变频率可改变音调
  *   
  * @电路参考（常见接法）：
  *   PB15 ──┬─ 1KΩ ── B（PNP 三极管基极）
  *         │
  *         └─ [蜂鸣器正极] ── VCC（5V）
  *            [蜂鸣器负极] ── PNP 发射极（E）── GND
  *            PNP 集电极（C）── GND
  *   
  *   或者更简单：PB15 ── N-MOS（IRLZ44N）── 蜂鸣器 ── GND
  *   
  * @为什么用推挽输出（GPIO_Mode_Out_PP）？
  *   - 推挽输出可以输出强高电平（3.3V）和强低电平（0V）
  *   - 足够驱动三极管或 MOS 管
  *   - 如果是开漏输出（Open Drain），需要外部上拉电阻才能输出高电平
  ******************************************************************************/

#include "stm32f10x.h"
#include "Delay.h"
#include "Buzzer.h"

/**
  * @brief   蜂鸣器初始化（配置 PB15 为推挽输出，初始不响）
  * @param   无
  * @retval  无
  * 
  * @步骤概览（共 2 大步）：
  *   1. 开启 GPIOB 时钟（APB2）
  *   2. 配置 PB15 为推挽输出（GPIO_Mode_Out_PP），初始高电平（不响）
  * 
  * @为什么初始高电平？
  *   - 因为本模块是"低电平触发"（PB15=0 → 响）
  *   - 初始高电平（PB15=1） → 三极管截止 → 蜂鸣器不响
  *   - 符合"上电静音"的原则
  */
void Buzzer_Init(void)
{
    /* ========= 第1步：开启 GPIOB 时钟 ========= */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    /* ========= 第2步：配置 PB15 为推挽输出 ========= */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   // 推挽输出（关键！）
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_15;      // PB15
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   // 输出速度 50MHz（足够）
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    /* ========= 第3步：初始高电平（不响）========= */
    /*
     * GPIO_SetBits() 将 PB15 设置为高电平（3.3V）
     * 蜂鸣器不响（因为低电平触发）
     */
    GPIO_SetBits(GPIOB, GPIO_Pin_15);    // 初始高电平（蜂鸣器不响）
}

/**
  * @brief   蜂鸣器鸣叫（输出低电平）
  * @param   无
  * @retval  无
  * 
  * @原理：
  *   - PB15 输出低电平（0V） → 三极管导通 → 蜂鸣器响
  *   - 函数名 Buzzer_ON() 表示"打开蜂鸣器"
  *   
  * @调用示例：
  *   Buzzer_ON();    // 开始响
  *   Delay_ms(200);  // 响 200ms
  *   Buzzer_OFF();   // 停止响
  */
void Buzzer_ON(void)
{
    /*
     * GPIO_ResetBits() 将 PB15 设置为低电平（0V）
     * 蜂鸣器响（因为低电平触发）
     */
    GPIO_ResetBits(GPIOB, GPIO_Pin_15);
}

/**
  * @brief   蜂鸣器停止（输出高电平）
  * @param   无
  * @retval  无
  * 
  * @原理：
  *   - PB15 输出高电平（3.3V） → 三极管截止 → 蜂鸣器不响
  *   - 函数名 Buzzer_OFF() 表示"关闭蜂鸣器"
  */
void Buzzer_OFF(void)
{
    /*
     * GPIO_SetBits() 将 PB15 设置为高电平（3.3V）
     * 蜂鸣器不响（因为低电平触发）
     */
    GPIO_SetBits(GPIOB, GPIO_Pin_15);
}

/**
  * @brief   蜂鸣器鸣叫指定时长（阻塞式）
  * @param   ms  鸣叫时长，单位：毫秒（ms）
  * @retval  无
  * 
  * @实现原理：
  *   1. 调用 Buzzer_ON() 开始响
  *   2. 延时 ms 毫秒（阻塞）
  *   3. 调用 Buzzer_OFF() 停止响
  *   
  * @为什么是阻塞式的？
  *   - 因为蜂鸣器"嘀"一声通常很短（50~200ms）
  *   - 阻塞式简单，不需要定时器或状态机
  *   - 如果需要非阻塞式，可以用定时中断或状态机（参考 LED 的 PWM 实现）
  *   
  * @调用示例：
  *   Buzzer_Beep(50);   // 嘀一声（50ms）
  *   Buzzer_Beep(200);  // 嘀一声（200ms）
  */
void Buzzer_Beep(uint16_t ms)
{
    Buzzer_ON();          // 开始响
    Delay_ms(ms);         // 延时 ms 毫秒（阻塞）
    Buzzer_OFF();         // 停止响
}
