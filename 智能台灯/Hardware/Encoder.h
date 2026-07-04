/******************************************************************************
  * @file    Encoder.h
  * @brief   旋转编码器驱动头文件（PB0=A相, PB1=B相, PA4=SW按键）
  * @author  杰哥（智能台灯项目）
  * @date    2026-06-11
  * 
  * @note    本模块提供 3 个函数：
  *           - Encoder_Init()    ：初始化 EXTI 中断 + GPIO 输入
  *           - Encoder_Get()    ：获取旋转增量（读取后自动清零）
  *           - Encoder_SW_Pressed()：检测 SW 按键是否按下（轮询）
  *
  * @旋转编码器（EC11 型号）硬件说明：
  *   - A 相（Clock）：PB0，上拉输入，EXTI0 中断（下降沿）
  *   - B 相（Direction）：PB1，上拉输入，EXTI1 中断（下降沿）
  *   - SW 按键：PA4，上拉输入，轮询检测（不中断）
  *   - COM 公共端：接 GND
  *   
  * @输出波形（正交编码）：
  *   顺时针（正转）时，A 相超前 B 相 90°
  *   逆时针（反转）时，B 相超前 A 相 90°
  *   
  * @中断服务函数（在 Encoder.c 中定义，启动文件中声明）：
  *   - EXTI0_IRQHandler()：PB0 下降沿 → 读 PB1 电平判断方向
  *   - EXTI1_IRQHandler()：PB1 下降沿 → 读 PB0 电平判断方向
  *   
  * @调用示例：
  *   // 在 main() 中：
  *   Encoder_Init();  // 初始化
  *   
  *   while (1) {
  *       int16_t diff = Encoder_Get();  // 读取增量，自动清零
  *       if (diff > 0) { // 顺时针 }
  *       if (diff < 0) { // 逆时针 }
  *       
  *       if (Encoder_SW_Pressed()) { // SW 按下 }
  *   }
  ******************************************************************************/

#ifndef __ENCODER_H
#define __ENCODER_H

/**
  * @brief   旋转编码器初始化
  * @param   无
  * @retval  无
  * 
  * @步骤概览（详见 Encoder.c 注释）：
  *   1. 开启 GPIOB 时钟（APB2）+ AFIO 时钟（APB2）
  *   2. 配置 PB0/PB1 为上拉输入（GPIO_Mode_IPU）
  *   3. 将 PB0 → EXTI_Line0，PB1 → EXTI_Line1（GPIO_EXTILineConfig()）
  *   4. 配置 EXTI 中断线（下降沿触发，使能）
  *   5. 配置 NVIC 优先级（抢占=1，子优先级：EXTI0=1，EXTI1=2）
  *   6. 配置 PA4 为上拉输入（SW 按键，轮询检测）
  * 
  * @注意：
  *   - 必须开启 AFIO 时钟，否则 EXTI 映射不生效！
  *   - EXTI 中断服务函数名必须和启动文件（startup_stm32f10x_md.s）一致
  *   - 如果函数名写错，中断触发时会跳转到"硬错误（HardFault）"
  */
void Encoder_Init(void);

/**
  * @brief   获取旋转编码器增量值（读取后自动清零）
  * @param   无
  * @retval  旋转增量值：
  *          - 正值 = 顺时针（正转）
  *          - 负值 = 逆时针（反转）
  *          - 0     = 没有转动
  * 
  * @"读取后清零"模式说明：
  *   - Encoder_Count 在 EXTI 中断中被修改（每次旋转 ±1）
  *   - 本函数读取 Encoder_Count 的值，然后将其清零
  *   - 下次调用时，只返回"自上次调用以来的增量"
  *   
  * @调用示例：
  *   int16_t diff = Encoder_Get();
  *   if (diff > 0) { Brightness += 5; }   // 顺时针：亮度 +5
  *   if (diff < 0) { Brightness -= 5; }   // 逆时针：亮度 -5
  * 
  * @线程安全：
  *   - 单生产者（中断）、单消费者（main）模式，无需关中断
  *   - 如果未来改成多消费者，需要加 __disable_irq() / __enable_irq() 保护
  */
int16_t Encoder_Get(void);

/**
  * @brief   检测编码器 SW 按键是否按下（轮询方式，无中断）
  * @param   无
  * @retval  1 = 按下，0 = 未按下
  * 
  * @检测原理：
  *   - SW 按键一端接 PA4，另一端接 GND
  *   - 按下时，PA4 被拉到低电平（读到 0）
  *   - 松开时，PA4 被内部上拉到 3.3V（读到 1）
  *   - 所以："按下" = (GPIO_ReadInputDataBit(PA4) == 0)
  *   
  * @为什么用轮询而不是中断？
  *   - SW 是机械按键，有抖动（按下/松开时会产生 5~10ms 的抖动）
  *   - 中断中不宜做延时消抖（中断服务函数应该"快进快出"）
  *   - 所以：在 main() 中轮询 + 延时消抖（详见 main.c 中的调用）
  *   
  * @调用示例（在 main() 中）：
  *   if (Encoder_SW_Pressed()) {
  *       Delay_ms(20);                       // 消抖
  *       if (Encoder_SW_Pressed()) { ... }    // 再次确认
  *       while (Encoder_SW_Pressed());        // 等待松开
  *   }
  */
uint8_t Encoder_SW_Pressed(void);

#endif
