/******************************************************************************
  * @file    LightSensor.c
  * @brief   光敏传感器驱动（ADC1_CH1，PA1）
  * @author  杰哥（智能台灯项目）
  * @date    2026-06-11
  * 
  * @硬件连接：
  *   PA1 (ADC1_CH1) ←── 光敏传感器 AO 引脚（模拟输出）
  *   GND            ←── 光敏传感器 GND
  *   VCC (3.3V)   ←── 光敏传感器 VCC
  *   
  * @光敏电阻（5516）原理：
  *   光敏电阻的阻值随光照强度变化：
  *   - 光照越强 → 电阻越小 → AO 输出电压越低 → ADC 值越小
  *   - 光照越弱 → 电阻越大 → AO 输出电压越高 → ADC 值越大
  *   
  *   所以：暗环境 → ADC 值大（接近 4095）→ LED 应该亮
  *         亮环境 → ADC 值小（接近 0）  → LED 应该灭
  *   
  * @模块电路（LM393 比较器）：
  *   光敏电阻 + 固定电阻 → 分压电路 → AO 输出模拟电压（0~3.3V）
  *   同时 LM393 会比较分压和电位器电压，输出数字量 DO（本项目不用 DO）
  *   
  * @ADC 参数说明（STM32F103 ADC 特性）：
  *   - 分辨率：12 位 → 输出范围 0~4095（2^12 = 4096）
  *   - 转换时间：采样时间 + 12.5 个 ADC 周期
  *   - ADC 时钟：必须由 PCLK2 分频得到，最大 14MHz
  *     PCLK2 = 72MHz，分频系数可选 2/4/6/8
  *     72MHz / 6 = 12MHz < 14MHz ✓（符合要求）
  *   
  * @参考手册：STM32F103 参考手册 RM0008 §11（ADC 章节）
  ******************************************************************************/

#include "stm32f10x.h"
#include "LightSensor.h"

/**
  * @brief   光敏传感器初始化（配置 ADC1_CH1）
  * @param   无
  * @retval  无
  * 
  * @步骤概览（共 6 大步）：
  *   1. 开启 ADC1 时钟（APB2）
  *   2. 开启 GPIOA 时钟（APB2）
  *   3. 配置 ADC 时钟分频（PCLK2/6 = 12MHz）
  *   4. 配置 PA1 为模拟输入模式（GPIO_Mode_AIN）
  *   5. 配置 ADC 参数（独立模式、单次转换、软件触发等）
  *   6. 使能 ADC，并执行校准（重要！）
  * 
  * @为什么 PA1 要配置为"模拟输入"（GPIO_Mode_AIN）？
  *   - 模拟输入模式下，GPIO 的施密特触发器被禁止
  *   - PA1 引脚直接连接到 ADC 输入通道，不经过数字逻辑
  *   - 如果配置为浮空输入/上拉输入，ADC 读数会不准！
  * 
  * @ADC 校准说明：
  *   - STM32 的 ADC 在出厂时没有校准，偏移误差可能较大
  *   - 校准可以减小偏移误差，提高转换精度
  *   - 校准步骤：复位校准 → 等待复位完成 → 开始校准 → 等待校准完成
  */
void LightSensor_Init(void)
{
    /* ========== 第1步：开启 ADC1 时钟 ========== */
    /*
     * ADC1/ADC2 挂载在 APB2 总线上（参考手册 §2.3）
     * 必须开启时钟，否则 ADC 寄存器无法访问！
     */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    
    /* ========== 第2步：开启 GPIOA 时钟 ========== */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    /* ========== 第3步：配置 ADC 时钟分频 ========== */
    /*
     * ADC 输入时钟（ADCCLK）必须由 PCLK2 分频得到
     * PCLK2 = 72MHz（默认）
     * 
     * 分频系数选择：
     *   - RCC_PCLK2_Div2 → 36MHz（超过 14MHz，不行！）
     *   - RCC_PCLK2_Div4 → 18MHz（超过 14MHz，不行！）
     *   - RCC_PCLK2_Div6 → 12MHz（✓ 小于 14MHz，可用）
     *   - RCC_PCLK2_Div8 →  9MHz（✓ 可用，但转换速度慢）
     * 
     * 选择 Div6（12MHz），在速度和精度之间取平衡
     */
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);       // ADCCLK = 72MHz/6 = 12MHz
    
    /* ========== 第4步：配置 PA1 为模拟输入 ========== */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AIN;   // 模拟输入模式（关键！）
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_1;     // PA1 = ADC1_CH1
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; // 模拟输入模式下，速度参数无效（可省略）
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    /* ========== 第5步：配置规则组通道 ========== */
    /*
     * ADC_RegularChannelConfig() 配置"规则组"的通道序列
     * 
     * 参数说明：
     *   - ADCx：ADC1 或 ADC2
     *   - ADC_Channel：通道号（0~17，其中 0~15 对应 PA0~PB15 等）
     *   - Rank：在规则组中的转换顺序（1~16）
     *   - ADC_SampleTime：采样时间（越长越准，但速度越慢）
     * 
     * 本项目：
     *   - 通道 1（PA1）
     *   - 第 1 个转换（因为我们只用一个通道）
     *   - 采样时间 55.5 周期 → 总转换时间 = 55.5 + 12.5 = 68 周期
     *     → 转换时间 = 68 / 12MHz ≈ 5.67μs
     */
    ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_55Cycles5);
    
    /* ========== 第6步：配置 ADC 参数 ========== */
    ADC_InitTypeDef ADC_InitStructure;
    
    /*
     * ADC_Mode：ADC 工作模式
     *   - ADC_Mode_Independent：独立模式（只用 ADC1，不和 ADC2 同步）
     *   - 其他模式：双 ADC 模式（同步注入、同步规则等）
     *   本项目只用一个 ADC，所以选独立模式
     */
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    
    /*
     * ADC_DataAlign：数据对齐方式
     *   - ADC_DataAlign_Right：右对齐（12 位数据放在 [11:0]，高位补 0）
     *   - ADC_DataAlign_Left：左对齐（12 位数据放在 [15:4]）
     *   
     *   右对齐更方便：直接读 ADCx->DR 就是 0~4095
     *   左对齐多用于"压缩"数据到 8 位（牺牲精度换速度）
     */
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    
    /*
     * ADC_ExternalTrigConv：外部触发转换源
     *   - ADC_ExternalTrigConv_None：不使用外部触发，用软件触发
     *   - 其他选项：TIMx_TRGO、EXTI_line11 等（用于定时自动采样）
     *   
     *   本项目用软件触发（想读的时候调用 ADC_SoftwareStartConvCmd()）
     */
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    
    /*
     * ADC_ContinuousConvMode：连续转换模式
     *   - ENABLE：转换完一个通道后，自动开始下一个转换（不停）
     *   - DISABLE：单次转换模式（转换完就停，需要再次触发）
     *   
     *   本项目用单次转换：每次读传感器时软件触发一次，读完就停
     */
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    
    /*
     * ADC_ScanConvMode：扫描模式
     *   - ENABLE：自动扫描所有规则组通道（多通道用）
     *   - DISABLE：只转换规则组第 1 个通道（单通道用）
     *   
     *   本项目只用 1 个通道，所以禁用扫描模式
     */
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    
    /*
     * ADC_NbrOfChannel：规则组通道数（1~16）
     *   - 扫描模式时，这个数决定转换多少个通道
     *   - 非扫描模式时，这个数其实没用（但必须设置）
     */
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    
    ADC_Init(ADC1, &ADC_InitStructure);
    
    /* ========== 第7步：使能 ADC ========== */
    /*
     * ADC_Cmd() 给 ADC_CR2 的 ADON 位置 1，给 ADC 上电
     * 上电后需要等待一段时间（t_STAB = 1μs）才能开始转换
     * 但标准库函数内部已经考虑了这个延迟，所以直接调用即可
     */
    ADC_Cmd(ADC1, ENABLE);
    
    /* ========== 第8步：ADC 校准（重要！）========== */
    /*
     * STM32 的 ADC 有偏移误差，需要通过校准来消除
     * 校准步骤（参考手册 §11.5.2）：
     *   1. 复位校准寄存器（ADC_RSTCAL）
     *   2. 等待复位完成（ADC_RSTCAL 被硬件清零）
     *   3. 开始校准（ADC_CAL）
     *   4. 等待校准完成（ADC_CAL 被硬件清零）
     * 
     * 注意：校准前必须先使能 ADC（ADC_Cmd(ENABLE)）
     */
    ADC_ResetCalibration(ADC1);                     // 复位校准寄存器
    while (ADC_GetResetCalibrationStatus(ADC1) == SET); // 等待复位完成
    
    ADC_StartCalibration(ADC1);                    // 开始校准
    while (ADC_GetCalibrationStatus(ADC1) == SET);   // 等待校准完成
}

/**
  * @brief   获取光敏传感器的 AD 值
  * @param   无
  * @retval  AD 值，范围：0（最亮，0V）~ 4095（最暗，3.3V）
  * 
  * @转换原理：
  *   1. 软件触发转换（ADC_SoftwareStartConvCmd()）
  *   2. 等待转换完成（EOC 标志位置 1）
  *   3. 读取数据寄存器（ADCx->DR）得到结果
  * 
  * @为什么用单次转换而不是连续转换？
  *   - 光敏传感器的值变化较慢（人眼感知的时间尺度是 100ms 级）
  *   - 连续转换会浪费 CPU 和 ADC 资源
  *   - 单次转换：想读的时候触发一次，读一次，简单高效
  * 
  * @EOC 标志（End of Conversion）：
  *   - 转换完成后，硬件自动将 ADC_SR 的 EOC 位置 1
  *   - 软件读取 ADCx->DR 后，硬件自动清零 EOC
  *   - 也可以用 ADC_GetFlagStatus() 查询 EOC
  */
uint16_t LightSensor_GetValue(void)
{
    /* 步骤1：软件触发 ADC 转换 */
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    
    /* 步骤2：等待转换完成（轮询 EOC 标志）*/
    /*
     * ADC_FLAG_EOC = 0x00000002（ADC_SR 的 bit1）
     * 转换完成时，硬件将此位置 1
     * 我们用 while(状态 == RESET) 阻塞等待，直到转换完成
     */
    while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
    
    /* 步骤3：读取转换结果（自动清零 EOC 标志）*/
    /*
     * ADC_GetConversionValue() 读取 ADCx->DR 寄存器
     * 返回值是 12 位右对齐的（0~4095）
     * 
     * 读取后，硬件自动清零 EOC 标志，下次转换可以正常进行
     */
    return ADC_GetConversionValue(ADC1);
}
