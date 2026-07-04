/******************************************************************************
  * @file    main_test.c
  * @brief   光敏传感器 ADC 测试程序
  *          极简版本：只读 PA1 的 ADC 值并显示在 OLED 上
  *          用于排查 ADC 读数为 0 的问题
  * 
  * @用法：
  *   1. 将此文件内容覆盖 main.c
  *   2. 编译烧录
  *   3. 看 OLED 屏幕上的 ADC 值是否随光照变化
  *   4. 用手遮光敏电阻 → ADC 值应该变大
  *   5. 用手电筒照 → ADC 值应该变小
  ******************************************************************************/

#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"

/* ==========================================================================
 * 简易 ADC 初始化（最小化版本，排除其他模块干扰）
 * ========================================================================== */
void ADC_Test_Init(void)
{
    /* 开启时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1  | 
                           RCC_APB2Periph_GPIOA, ENABLE);
    
    /* ADC 时钟分频 */
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);    // 12MHz
    
    /* PA1 模拟输入 */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AIN;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    /* 配置规则组通道 */
    ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_55Cycles5);
    
    /* 配置 ADC 参数 */
    ADC_InitTypeDef ADC_InitStructure;
    ADC_InitStructure.ADC_Mode               = ADC_Mode_Independent;
    ADC_InitStructure.ADC_DataAlign          = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_ExternalTrigConv   = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;  // 单次转换
    ADC_InitStructure.ADC_ScanConvMode       = DISABLE;   // 单通道
    ADC_InitStructure.ADC_NbrOfChannel      = 1;
    ADC_Init(ADC1, &ADC_InitStructure);
    
    /* 使能 ADC */
    ADC_Cmd(ADC1, ENABLE);
    
    /* 校准 */
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1) == SET);
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1) == SET);
}

/**
  * @brief   读取 ADC 值（带简单滤波：采 8 次取平均）
  *          如果 ADC 本身有问题，单次读数可能为 0；
  *          用多次采样 + 平均可以排除偶尔的异常读数
  */
uint16_t ADC_Read(void)
{
    uint32_t sum = 0;
    uint8_t i;
    
    for (i = 0; i < 8; i++)
    {
        ADC_SoftwareStartConvCmd(ADC1, ENABLE);
        while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
        sum += ADC_GetConversionValue(ADC1);
    }
    
    return (uint16_t)(sum / 8);
}

/**
  * @brief   主函数 —— ADC 测试程序
  ******************************************************************************/
int main(void)
{
    uint16_t adc_val;
    uint16_t adc_min = 4095;
    uint16_t adc_max = 0;
    
    /* 初始化 OLED 和 ADC */
    OLED_Init();
    ADC_Test_Init();
    
    /* 显示标题 */
    OLED_ShowString(1, 1, "ADC Test (PA1)");
    OLED_ShowString(2, 1, "Val:");
    OLED_ShowString(3, 1, "Min:");
    OLED_ShowString(4, 1, "Max:");
    
    while (1)
    {
        /* 读取 ADC */
        adc_val = ADC_Read();
        
        /* 记录最小/最大值（观察是否有变化） */
        if (adc_val < adc_min) adc_min = adc_val;
        if (adc_val > adc_max) adc_max = adc_val;
        
        /* 显示当前值 */
        OLED_ShowNum(2, 6, adc_val, 4);   // 当前 ADC 值
        OLED_ShowNum(3, 6, adc_min, 4);    // 最小值
        OLED_ShowNum(4, 6, adc_max, 4);    // 最大值
        
        /* 
         * 如果 min 和 max 始终相同（都是 0 或相同值），
         * 说明 PA1 上确实没有信号变化 → 硬件问题
         */
        
        Delay_ms(200);  // 每 200ms 刷新一次
    }
}
