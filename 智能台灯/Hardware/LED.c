/*******************************************************************************
  * @file    LED.c
  * @brief   LED 台灯驱动（TIM2_CH1 PWM 调光）
  * @author  杰哥（智能台灯项目）
  * @date    2026-06-11
  * 
  * @硬件连接：
  *   PA0 (TIM2_CH1)  ────→ LED 台灯（通过三极管/MOS管驱动）
  *   
  * @PWM 参数计算（重要！）：
  *   - 定时器时钟源：72 MHz（内部时钟）
  *   - 预分频器 PSC = 720 - 1 = 719
  *     → 定时器时钟 = 72MHz / 720 = 100 KHz
  *   - 自动重装值 ARR = 100 - 1 = 99
  *     → PWM 频率 = 100KHz / 100 = 1 KHz
  *     → 分辨率 = 100 级（0~99，对应 0%~100% 占空比）
  *   
  *   PWM 频率 1KHz 的好处：
  *     - 远高于人眼闪烁融合频率（约 50Hz），看不到闪烁
  *     - 远低于 LED 的响应极限，亮度调节平滑
  *   
  * @PWM 模式说明（PWM1 vs PWM2）：
  *   - PWM1：CNT < CCR 时，输出有效电平；CNT >= CCR 时，输出无效电平
  *   - PWM2：CNT < CCR 时，输出无效电平；CNT >= CCR 时，输出有效电平
  *   
  *   本项目使用 PWM1 + 高电平有效 → 
  *     CCR = 0   → 占空比 0%  → LED 灭
  *     CCR = 50  → 占空比 50% → LED 半亮
  *     CCR = 99  → 占空比 99% → LED 几乎全亮（100% 需写 100，但 ARR=99）
  *   
  * @note    LED 是通过三极管（S8050）或 MOS 管（IRLZ44N）驱动的，
  *          PA0 输出高电平 → 三极管导通 → LED 亮
  *          PA0 输出低电平 → 三极管截止 → LED 灭
  *          PWM 的实质：快速切换"导通/截止"，利用人眼视觉暂留形成"调光"效果
  ******************************************************************************/

#include "stm32f10x.h"
#include "LED.h"

/**
  * @brief   LED 台灯初始化（配置 TIM2_CH1 为 PWM 输出）
  * @param   无
  * @retval  无
  * 
  * @步骤概览（共 4 大步）：
  *   1. 开启时钟（TIM2 需要 APB1 时钟，GPIOA 需要 APB2 时钟）
  *   2. 配置 PA0 为复用推挽输出（AF_PP）
  *   3. 配置 TIM2 时基单元（PSC + ARR → 决定 PWM 频率和分辨率）
  *   4. 配置输出比较单元（OC1 → 对应 CH1，决定 PWM 模式和初始占空比）
  *   5. 启动定时器
  * 
  * @为什么 PA0 要配置为"复用推挽输出"（GPIO_Mode_AF_PP）？
  *   - 普通 GPIO 输出：由 GPIO_ODR 寄存器直接控制引脚电平
  *   - 复用功能输出：由片上外设（这里是 TIM2）控制引脚电平
  *   - PWM 信号是 TIM2 硬件自动产生的，所以必须配置为"复用"模式
  *   - "推挽"：可以输出强高电平和强低电平（适合驱动 LED）
  */
void LED_Init(void)
{
    /* ========== 第1步：开启时钟 ========== */
    /*
     * TIM2 是通用定时器，挂载在 APB1 总线上（参考 STM32F103 参考手册 §2.3）
     * GPIOA 挂载在 APB2 总线上
     * 必须同时开启两者的时钟，否则配置不生效！
     */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);    // 开启 TIM2 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);  // 开启 GPIOA 时钟
    
    /* ========== 第2步：配置 PA0 为复用推挽输出 ========== */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;     // 复用推挽输出（关键！）
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;          // PA0 = TIM2_CH1
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     // 输出速度 50MHz（足够）
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    /* ========== 第3步：配置 TIM2 时基单元 ========== */
    /*
     * 选择定时器时钟源：
     *   - TIM_InternalClockConfig()：使用内部时钟（72MHz）
     *   - 如果使用外部时钟源（比如 ETR 引脚输入），则用 TIM_ETRClockMode1Config()
     *   
     * 我们这里用内部 72MHz 时钟，所以调用 InternalClockConfig
     */
    TIM_InternalClockConfig(TIM2);
    
    /*
     * 配置时基单元（TIM_TimeBaseInitTypeDef）
     * 
     * 定时器计数频率 = 输入时钟 / (PSC + 1)
     * PWM 频率 = 计数频率 / (ARR + 1)
     * 
     * 本项目的参数：
     *   PSC = 720 - 1 = 719  → 计数频率 = 72MHz / 720 = 100 KHz
     *   ARR = 100 - 1 = 99   → PWM 频率 = 100KHz / 100 = 1 KHz
     *   PWM 分辨率 = ARR + 1 = 100 级（0~99，对应 0%~99%）
     *   
     * 为什么 ARR = 99 而不是 100？
     *   - 因为 STM32 的 PWM 是"向上计数"模式，从 0 计数到 ARR
     *   - ARR = 99 时，一个 PWM 周期包含 100 个计数（0~99）
     *   - 所以占空比 = CCR / (ARR + 1) = CCR / 100
     */
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision     = TIM_CKD_DIV1;       // 时钟分频：不分频（72MHz）
                                                                          // 这个分频只影响 ETR 和死区，对 PWM 无影响
    TIM_TimeBaseInitStructure.TIM_CounterMode       = TIM_CounterMode_Up;  // 向上计数模式
    TIM_TimeBaseInitStructure.TIM_Period           = 100 - 1;           // ARR = 99（PWM 分辨率 100 级）
    TIM_TimeBaseInitStructure.TIM_Prescaler        = 720 - 1;            // PSC = 719（计数频率 100KHz）
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;                  // 重复计数器（高级定时器才有，通用定时器写 0）
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
    
    /* ========== 第4步：配置输出比较单元（OC1 = CH1） ========== */
    /*
     * 输出比较（OC）单元负责将 CNT 和 CCR 比较，产生 PWM 波形
     * TIM2 有 4 个 OC 单元：OC1/OC2/OC3/OC4，对应 CH1/CH2/CH3/CH4
     * 
     * 本项目用 OC1（CH1），因为 LED 接在 PA0（TIM2_CH1）
     */
    TIM_OCInitTypeDef TIM_OCInitStructure;
    
    /*
     * 先调用 TIM_OCStructInit() 给结构体赋默认值
     * 避免因为某些成员没赋值而产生奇怪的行为
     */
    TIM_OCStructInit(&TIM_OCInitStructure);
    
    /*
     * 配置 PWM 模式：
     *   - TIM_OCMode_PWM1：CNT < CCR 时输出有效电平，CNT >= CCR 时输出无效电平
     *   - TIM_OCPolarity_High：有效电平是高电平（CCR 越大，高电平时间越长，LED 越亮）
     *   - TIM_OutputState_Enable：使能输出（如果不使能，引脚保持高阻态）
     *   - TIM_Pulse = 0：初始占空比 = 0 / 100 = 0%（LED 灭）
     * 
     * @PWM1 模式波形示意（ARR=99, CCR=30）：
     *   0   30   99
     *   ├────┼────┤
     *   ████████████░░░░░░░░░░░░  ← CNT < CCR（30）时输出高电平
     *   │    │    │
     *   └────┴────┘
     *   占空比 = 30 / 100 = 30%
     */
    TIM_OCInitStructure.TIM_OCMode       = TIM_OCMode_PWM1;       // PWM 模式 1
    TIM_OCInitStructure.TIM_OCPolarity   = TIM_OCPolarity_High;   // 有效电平：高电平
    TIM_OCInitStructure.TIM_OutputState  = TIM_OutputState_Enable;// 使能输出
    TIM_OCInitStructure.TIM_Pulse        = 0;                     // 初始占空比 0%（LED 灭）
    TIM_OC1Init(TIM2, &TIM_OCInitStructure);                     // 将配置写入 OC1（CH1）
    
    /* ========== 第5步：启动定时器 ========== */
    /*
     * TIM_Cmd() 将 TIM2_CR1 的 bit0（CEN）置 1，定时器开始计数
     * 此后硬件自动产生 PWM 波形，CPU 可以去干别的事情（非阻塞！）
     */
    TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief   设置 LED 亮度（修改 TIM2_CCR1 寄存器）
  * @param   brightness  亮度值，范围：0（灭）~ 100（最亮）
  * @retval  无
  * 
  * @原理：
  *   - LED 亮度由 PWM 占空比决定
  *   - 占空比 = CCR / (ARR + 1)
  *   - 本项目 ARR = 99，所以占空比 = CCR / 100
  *   
  *   brightness = 0   → CCR = 0   → 占空比 0%   → LED 灭
  *   brightness = 50  → CCR = 50  → 占空比 50% → LED 半亮
  *   brightness = 100 → CCR = 100 → 占空比 100%（ARR=99，所以实际上是 99%）
  *   
  * @为什么 brightness 最大是 100 而不是 99？
  *   - 因为 LED_SetBrightness(100) 时，TIM_SetCompare1(TIM2, 100)
  *   - 但 ARR = 99，CNT 永远到不了 100
  *   - 所以占空比 = 100 / (99 + 1) = 100%（因为 CNT 从 0 到 99，CCR=100 永远大于 CNT）
  *   - STM32 的 PWM 硬件会自动处理这种情况：CCR > ARR 时，输出持续有效电平
  *   - 所以 brightness = 100 时，LED 确实是 100% 亮度的！
  *   
  * @人眼非线性特性（选读）：
  *   - 人眼对亮度的感知不是线性的（韦伯-费希纳定律）
  *   - 所以更好的做法是采用伽马校正（gamma correction）：
  *     PWM_value = (uint8_t)(pow(brightness / 100.0, 2.2) * 100);
  *   - 但本项目为了简单，直接用线性映射，效果也够用
  */
void LED_SetBrightness(uint8_t brightness)
{
    /*
     * 保护：如果 brightness > 100，强制截断为 100
     * 虽然 TIM_SetCompare1() 可以接受 0~65535，但超过 100 没有意义
     */
    if (brightness > 100)
        brightness = 100;
    
    /*
     * TIM_SetCompare1() 修改 CCR1 寄存器
     * CCR1 = 0   → 占空比 0%
     * CCR1 = 50  → 占空比 50%
     * CCR1 = 100 → 占空比 100%（因为 CCR > ARR，输出持续高电平）
     * 
     * 这个函数是非阻塞的！调用后立即返回，PWM 由硬件继续产生
     */
    TIM_SetCompare1(TIM2, brightness);
}
