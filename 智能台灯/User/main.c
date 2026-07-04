/******************************************************************************
  * @file    main.c
  * @brief   「智能台灯」主程序（四模式循环：自动/手动/定时设置/倒计时）
  * @author  杰哥（智能台灯项目）
  * @date    2026-06-11
  *
  * @硬件连接总览：
  *   PA0 (TIM2_CH1)  → LED 台灯（PWM 调光，0~100 级）
  *   PA1 (ADC1_CH1)  → 光敏传感器 AO（0~4095，12位ADC）
  *   PA2 (GPIO_Input) → 按键 K（上拉输入，按下接地）
  *   PA4 (GPIO_Input) → 编码器 SW（上拉输入，按下接地，预留）
  *   PB0 (EXTI0)      → 旋转编码器 A 相（上拉输入，EXTI 中断）
  *   PB1 (EXTI1)      → 旋转编码器 B 相（上拉输入，EXTI 中断）
  *   PB8 (GPIO_Out)   → OLED SCL（软件 I2C，输出）
  *   PB9 (GPIO_Out)   → OLED SDA（软件 I2C，输出）
  *   PB15(GPIO_Out)   → 蜂鸣器（低电平触发，PNP 三极管驱动）
  *
  * @工作模式（4 个，按 PA2 按键顺序循环）：
  *   MODE_AUTO（0）          → 光敏传感器自动控制 LED 亮度
  *   MODE_MANUAL（1）        → 旋转编码器手动控制 LED 亮度
  *   MODE_POMO_SETTING（2）  → 番茄钟时间设置（旋转编码器调分钟数）
  *   MODE_POMO_RUNNING（3）  → 番茄钟倒计时运行
  *
  * @按键流程图（一个按键走天下）：
  *                  ┌─────────┐
  *           ┌─────→│  AUTO   │─────┐
  *           │      │ 光敏调光 │     │ 按PA2
  *           │      └─────────┘     │
  *           │                      ↓
  *           │      ┌─────────┐
  *           │      │ MANUAL  │ 旋转编码器调亮度
  *           │      │ 手动调光 │
  *           │      └─────────┘
  *           │            │ 按PA2
  *           │            ↓
  *           │      ┌─────────────┐
  *           │      │POMO_SETTING │ 旋转编码器调时间
  *           │      │ 定时时间设置 │
  *           │      └─────────────┘
  *           │            │ 按PA2
  *           │            ↓
  *           │      ┌─────────────┐
  *           │      │POMO_RUNNING │ 倒计时中...
  *           │      │ 番茄钟倒计时 │ ─── 到时 → 自动回AUTO
  *           │      └─────────────┘
  *           │            │ 按PA2（提前退出）
  *           └────────────┘
  *
  * @参考：
  *   - 江协科技 STM32 入门教程（标准外设库 V3.5.0）
  *   - STM32F103 参考手册 RM0008（中文）
  *   - Cortex-M3 技术参考手册（SysTick 章节）
  ******************************************************************************/

#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "LED.h"
#include "LightSensor.h"
#include "Encoder.h"
#include "Buzzer.h"
#include "Button.h"

/* ==========================================================================
 * 宏定义：4 个工作模式
 * ==========================================================================
 * AUTO → MANUAL → POMO_SETTING → POMO_RUNNING → AUTO ...
 * 按一次 PA2 按键，Mode 自增 1，到头回到 0
 * ========================================================================== */
#define MODE_AUTO          0   // 自动调光（光敏传感器）
#define MODE_MANUAL        1   // 手动调光（旋转编码器）
#define MODE_POMO_SETTING  2   // 番茄钟设置（旋转编码器调时间）
#define MODE_POMO_RUNNING  3   // 番茄钟倒计时运行

/* ==========================================================================
 * 全局变量
 * ========================================================================== */
uint8_t  Mode;              // 当前工作模式（0/1/2/3）
uint8_t  Brightness;        // LED 亮度 0~100
uint16_t LightValue;        // 光敏传感器 AD 值 0~4095
int16_t  EncoderValue;      // 编码器增量（正=顺时针，负=逆时针）

uint16_t PomodoroMinutes;   // 番茄钟剩余分钟数
uint16_t PomodoroSeconds;   // 番茄钟剩余秒数
uint16_t PomodoroTotal;     // 番茄钟总秒数（设置态时滚动调节的就是这个）

/* ----- 防闪烁：记录上次显示值，只在变化时才刷新 OLED ----- */
uint8_t  LastMode;          // 上次刷新时的模式
uint8_t  LastBrightness;    // 上次刷新时的亮度
uint16_t LastLightValue;    // 上次刷新时的光照值
uint16_t LastPomoMinutes;   // 上次刷新时的番茄钟分钟
uint16_t LastPomoSeconds;   // 上次刷新时的番茄钟秒数
uint16_t LastPomoTotal;     // 上次刷新时的番茄钟总秒数

/* ==========================================================================
 * 函数定义
 * ========================================================================== */

/**
  * @brief   系统初始化（初始化所有硬件模块 + 全局变量）
  */
void System_Init(void)
{
    OLED_Init();
    LED_Init();
    LightSensor_Init();
    Encoder_Init();
    Buzzer_Init();
    Button_Init();

    OLED_ShowString(1, 1, "Smart Lamp v1.1");
    Delay_ms(1000);
    OLED_Clear();

    Mode          = MODE_AUTO;
    Brightness    = 50;
    PomodoroTotal = 10 * 60;    // 默认 10 分钟
}

/* ----- 前向声明：OLED_Update 在下方定义，这里先声明以便 OLED_Update_Smart 调用 ----- */
void OLED_Update(void);

/**
  * @brief   智能刷新：只在显示内容变化时才更新 OLED
  *
  * @原理：
  *   1. 比较当前值与上次显示值
  *   2. 有变化 → 调用 OLED_Update() 重绘 + 保存新值
  *   3. 无变化 → 跳过，零 I2C 通信
  *   4. 这样在 AUTO 模式下，光线稳定时屏幕完全不刷新，彻底消除闪烁
  *
  * @注意：
  *   首次调用（LastMode != Mode）或强制刷新时，无条件重绘
  */
void OLED_Update_Smart(uint8_t force)
{
    uint8_t need_update = 0;

    /* 模式变了 → 必须刷新 */
    if (force || LastMode != Mode)
    {
        need_update = 1;
    }
    else
    {
        switch (Mode)
        {
            case MODE_AUTO:
                if (LastBrightness != Brightness || LastLightValue != LightValue)
                    need_update = 1;
                break;
            case MODE_MANUAL:
                if (LastBrightness != Brightness)
                    need_update = 1;
                break;
            case MODE_POMO_SETTING:
                if (LastPomoTotal != PomodoroTotal)
                    need_update = 1;
                break;
            case MODE_POMO_RUNNING:
                if (LastPomoMinutes != PomodoroMinutes || LastPomoSeconds != PomodoroSeconds)
                    need_update = 1;
                break;
        }
    }

    if (need_update)
    {
        OLED_Update();
        /* 保存当前值作为"上次显示值" */
        LastMode        = Mode;
        LastBrightness  = Brightness;
        LastLightValue  = LightValue;
        LastPomoMinutes = PomodoroMinutes;
        LastPomoSeconds = PomodoroSeconds;
        LastPomoTotal   = PomodoroTotal;
    }
}
void OLED_Update(void)
{
    /* ----- 不先清屏，直接覆盖写入，消除闪烁 -----
     * 原理：先写空格再写内容 = 人眼看到"空白帧"→闪烁
     *       直接覆盖 = 旧内容瞬间变新内容，无空白帧
     * 注意：所有字符串固定等宽，无需补空格擦除旧内容
     *       OLED_ShowNum 固定位数显示，零值=000
     *       模式切换时由 Mode_Switch() 调用 OLED_Clear()
     */

    switch (Mode)
    {
        /* ──────── 模式 0：自动调光 ──────── */
        case MODE_AUTO:
            OLED_ShowString(1, 1, "Mode: Auto      ");  // 末尾空格覆盖旧内容
            OLED_ShowString(2, 1, "Bright:      ");     // 末尾空格覆盖旧内容
            OLED_ShowNum(2, 8, Brightness, 3);
            OLED_ShowChar(2, 11, '%');
            OLED_ShowString(3, 1, "Light:       ");     // 末尾空格覆盖旧内容
            OLED_ShowNum(3, 7, LightValue, 4);
            break;

        /* ──────── 模式 1：手动调光 ──────── */
        case MODE_MANUAL:
            OLED_ShowString(1, 1, "Mode: Manual    ");
            OLED_ShowString(2, 1, "Bright:      ");
            OLED_ShowNum(2, 8, Brightness, 3);
            OLED_ShowChar(2, 11, '%');
            OLED_ShowString(3, 1, "Turn knob to  ");
            OLED_ShowString(4, 1, "adjust         ");
            break;

        /* ──────── 模式 2：番茄钟设置 ──────── */
        case MODE_POMO_SETTING:
            OLED_ShowString(1, 1, "Set Timer       ");
            OLED_ShowString(2, 1, "Time:          ");
            OLED_ShowNum(2, 6, PomodoroTotal / 60, 2);
            OLED_ShowString(2, 9, "min ");
            OLED_ShowString(3, 1, "Turn to adjust ");
            break;

        /* ──────── 模式 3：番茄钟倒计时 ──────── */
        case MODE_POMO_RUNNING:
            OLED_ShowString(1, 1, "Pomodoro Run    ");
            OLED_ShowString(2, 1, "Time:     ");
            OLED_ShowNum(2, 7, PomodoroMinutes, 2);
            OLED_ShowChar(2, 9, ':');
            OLED_ShowNum(2, 10, PomodoroSeconds, 2);
            OLED_ShowString(2, 12, "    ");              // 覆盖可能的残留字符
            break;
    }
}

/**
  * @brief   自动调光处理（光敏传感器 → 自动设置 LED 亮度）
  */
void AutoMode_Process(void)
{
    uint16_t adc;
    adc = LightSensor_GetValue();
    LightValue = adc;

    if (adc <= 800)
        Brightness = 0;
    else if (adc >= 3500)
        Brightness = 100;
    else
        Brightness = (adc - 800) * 100 / (3500 - 800);

    LED_SetBrightness(Brightness);
}

/**
  * @brief   手动调光处理（旋转编码器 → 调节 LED 亮度，±5 级/格）
  */
void ManualMode_Process(void)
{
    EncoderValue = Encoder_Get();
    if (EncoderValue != 0)
    {
        if (EncoderValue > 0)
        {
            if (Brightness <= 95) Brightness += 5;
            else Brightness = 100;
        }
        else
        {
            if (Brightness >= 5) Brightness -= 5;
            else Brightness = 0;
        }
        LED_SetBrightness(Brightness);
    }
}

/**
  * @brief   番茄钟倒计时（秒递减，每秒调用一次）
  */
void Pomodoro_Countdown(void)
{
    if (PomodoroSeconds > 0)
        PomodoroSeconds--;
    else if (PomodoroMinutes > 0)
    {
        PomodoroMinutes--;
        PomodoroSeconds = 59;
    }
}

/**
  * @brief   番茄钟结束提醒（LED 闪烁 5 次 + 蜂鸣器）
  */
void Pomodoro_Alarm(void)
{
    uint8_t i;
    for (i = 0; i < 5; i++)
    {
        LED_SetBrightness(100);
        Buzzer_ON();
        Delay_ms(200);
        LED_SetBrightness(0);
        Buzzer_OFF();
        Delay_ms(200);
    }
    LED_SetBrightness(Brightness);
}

/**
  * @brief   模式切换（一键走天下）
  *
  * @逻辑：
  *   Mode++（0→1→2→3→0→1...）
  *   进入倒计时模式时，自动装载计时器
  *   每次切换都清屏 + 蜂鸣一声
  */
void Mode_Switch(void)
{
    Mode++;
    if (Mode > MODE_POMO_RUNNING)
        Mode = MODE_AUTO;

    /* 进入倒计时：装载计时器 + 点亮 LED */
    if (Mode == MODE_POMO_RUNNING)
    {
        PomodoroMinutes = PomodoroTotal / 60;
        PomodoroSeconds = PomodoroTotal % 60;
        LED_SetBrightness(Brightness);
    }

    OLED_Clear();
    Buzzer_Beep(50);
}

/* ==========================================================================
 * 主函数
 * ========================================================================== */
int main(void)
{
    System_Init();

    /* 首次绘制：强制刷新 */
    OLED_Update();
    LastMode        = Mode;
    LastBrightness  = Brightness;
    LastLightValue  = LightValue;
    LastPomoMinutes = PomodoroMinutes;
    LastPomoSeconds = PomodoroSeconds;
    LastPomoTotal   = PomodoroTotal;

    while (1)
    {
        /* =============================================================
         * 按键检测（PA2）：任何模式下按一下 → 切换到下一个模式
         * ============================================================= */
        if (Button_IsPressed())
        {
            Mode_Switch();
            OLED_Update_Smart(1);  // 强制刷新（模式已变）
        }

        /* =============================================================
         * 根据当前模式执行对应逻辑
         * =============================================================
         * 每个模式都用 n 段 × 20ms 的延时，每段检查按键，
         * 这样按键响应延迟不超过 20ms。
         * ============================================================= */
        switch (Mode)
        {
            /* ──────── 模式 0：自动调光 ──────── */
            case MODE_AUTO:
            {
                AutoMode_Process();
                OLED_Update_Smart(0);  // 智能刷新（值不变则跳过）
                /* 10段×20ms = 200ms，每段可响应按键 */
                uint8_t _i;
                for (_i = 0; _i < 10; _i++)
                {
                    if (Button_IsPressed())
                    {
                        Mode_Switch();
                        OLED_Update_Smart(1);  // 强制刷新
                        break;
                    }
                    Delay_ms(20);
                }
                break;
            }

            /* ──────── 模式 1：手动调光 ──────── */
            case MODE_MANUAL:
            {
                ManualMode_Process();
                OLED_Update_Smart(0);  // 智能刷新
                /* 3段×20ms = 60ms */
                uint8_t _i;
                for (_i = 0; _i < 3; _i++)
                {
                    if (Button_IsPressed())
                    {
                        Mode_Switch();
                        OLED_Update_Smart(1);  // 强制刷新
                        break;
                    }
                    Delay_ms(20);
                }
                break;
            }

            /* ──────── 模式 2：番茄钟设置 ──────── */
            case MODE_POMO_SETTING:
            {
                /* 旋转编码器调节总时间（每次 ±1 分钟）*/
                EncoderValue = Encoder_Get();
                if (EncoderValue != 0)
                {
                    if (EncoderValue > 0)
                    {
                        if (PomodoroTotal < 60 * 60)
                            PomodoroTotal += 60;
                    }
                    else
                    {
                        if (PomodoroTotal > 1 * 60)
                            PomodoroTotal -= 60;
                    }
                    OLED_Update_Smart(0);  // 时间变了才刷新
                }
                /* 3段×20ms = 60ms */
                uint8_t _i;
                for (_i = 0; _i < 3; _i++)
                {
                    if (Button_IsPressed())
                    {
                        Mode_Switch();    // 进入倒计时模式
                        OLED_Update_Smart(1);  // 强制刷新
                        break;
                    }
                    Delay_ms(20);
                }
                break;
            }

            /* ──────── 模式 3：番茄钟倒计时 ──────── */
            case MODE_POMO_RUNNING:
            {
                Pomodoro_Countdown();
                OLED_Update_Smart(0);  // 每秒刷新一次倒计时
                LED_SetBrightness(Brightness);

                /* 50段×20ms = 1000ms（1秒） */
                uint8_t _i;
                for (_i = 0; _i < 50; _i++)
                {
                    if (Button_IsPressed())
                    {
                        /* 用户按按键提前退出 → 回到自动模式 */
                        Mode = MODE_AUTO;
                        OLED_Clear();
                        OLED_Update_Smart(1);  // 强制刷新
                        break;
                    }
                    Delay_ms(20);
                }

                /* 检查是否到时 */
                if (PomodoroMinutes == 0 && PomodoroSeconds == 0)
                {
                    Pomodoro_Alarm();
                    /* 自动回到自动模式 */
                    Mode = MODE_AUTO;
                    Brightness = 50;
                    LED_SetBrightness(Brightness);
                    OLED_Clear();
                    OLED_Update_Smart(1);  // 强制刷新
                }
                break;
            }
        }
    }
}
