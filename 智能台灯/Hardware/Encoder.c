/******************************************************************************
  * @file    Encoder.c
  * @brief   旋转编码器驱动（PB0=A相, PB1=B相, PA4=SW按键）
  * @author  杰哥（智能台灯项目）
  * @date    2026-06-11
  * 
  * @旋转编码器原理（正交编码）：
  *   旋转编码器输出 A、B 两相方波，相位差 90°（正交）
  *   
  *   顺时针旋转（正转）时序：
  *     A:   __┴────┬────┴────   (A 下降沿时，B = 1)
  *     B:   ───┴────┬────┴──   (B 下降沿时，A = 0)
  *   
  *   逆时针旋转（反转）时序：
  *     A:   __┴────┬────┴────   (A 下降沿时，B = 0)
  *     B:   ──┴────┬────┴───   (B 下降沿时，A = 1)
  *   
  *   方向判断原理（在 A 相边沿读 B 相电平）：
  *     - A 下降沿时，若 B=1 → 顺时针（A 超前 B）
  *     - A 下降沿时，若 B=0 → 逆时针（B 超前 A）
  *   
  * @接线说明：
  *   PB0 (EXTI_Line0) ←── 编码器 A 相（时钟相）
  *   PB1 (EXTI_Line1) ←── 编码器 B 相（方向相）
  *   PA4 (GPIO_Input) ←── 编码器 SW 按键（按下对地短路）
  *   
  *   ⚠️ 注意：A/B 相需要上拉电阻（芯片内部上拉已使能）
  *             编码器公共端（COM）接 GND
  *   
  * @中断策略：
  *   - 使用 EXTI 外部中断检测 A/B 相边沿（下降沿触发）
  *   - 在中断服务函数中读另一相电平，判断方向
  *   - 每转一格，A/B 相各产生一个下降沿，但只有其中一个会改变计数
  *     （本代码采用简化策略：A 下降沿处理反转，B 下降沿处理正转）
  *   
  * @线程安全说明：
  *   - Encoder_Count 只在 EXTI 中断中被修改（写操作）
  *   - Encoder_Count 只在 main() 循环中被读取（读操作）
  *   - 单生产者（中断）、单消费者（main），无需关中断保护
  *   - 如果未来改成多消费者，需要加 __disable_irq() / __enable_irq() 保护
  ******************************************************************************/

#include "stm32f10x.h"
#include "Encoder.h"

/* 全局变量：旋转编码器计数值（正=正转，负=反转）*/
int16_t Encoder_Count;   // 取值范围：-32768 ~ +32767（足够用）

/**
  * @brief   旋转编码器初始化（配置 EXTI 中断 + GPIO 输入）
  * @param   无
  * @retval  无
  * 
  * @步骤概览（共 5 大步）：
  *   1. 开启 GPIOB 时钟（APB2）和 AFIO 时钟（APB2，EXTI 需要！）
  *   2. 配置 PB0/PB1 为上拉输入（GPIO_Mode_IPU）
  *   3. 将 PB0/PB1 映射到 EXTI_Line0/EXTI_Line1（GPIO_EXTILineConfig()）
  *   4. 配置 EXTI 中断线（下降沿触发，使能）
  *   5. 配置 NVIC 中断优先级（抢占优先级 + 子优先级）
  *   6. 配置 PA4 为上拉输入（编码器 SW 按键，轮询检测，不中断）
  * 
  * @为什么要开启 AFIO 时钟？
  *   - EXTI 中断线选择（PB0 → EXTI_Line0）是通过 AFIO_EXTICR 寄存器配置的
  *   - AFIO 时钟默认关闭，必须手动开启，否则 EXTI 映射不生效！
  *   - 开启方法：RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE)
  * 
  * @EXTI 中断线映射规则（参考 STM32F103 参考手册 §10.2.5）：
  *   - PAx/PBx/PCx/PDx → EXTI_Linex（x = 0~15）
  *   - 即：GPIO_Pin_0 无论哪个端口，都映射到 EXTI_Line0
  *   - 但同一时间，EXTI_Line0 只能映射到一个 GPIO 引脚
  *   - 本项目：PB0 → EXTI_Line0，PB1 → EXTI_Line1（通过 AFIO_EXTICR 配置）
  * 
  * @NVIC 优先级分组说明（Group_2）：
  *   - Group_2：2 位抢占优先级（0~3），2 位子优先级（0~3）
  *   - 抢占优先级：高优先级（数值小）可以打断低优先级（数值大）的中断
  *   - 子优先级：只有当两个中断同时发生时，子优先级高的先执行
  *   - 本项目：EXTI0 和 EXTI1 的抢占优先级都是 1（同级，互不抢占）
  *                 EXTI0 的子优先级 = 1，EXTI1 的子优先级 = 2
  *                 → 如果同时触发，EXTI0 先执行（子优先级高）
  */
void Encoder_Init(void)
{
    /* ========== 第1步：开启时钟 ========== */
    /*
     * GPIOB 时钟：PB0/PB1 需要
     * AFIO 时钟：EXTI 映射需要（⚠️ 容易忘记开启！）
     */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    
    /* ========== 第2步：配置 PB0/PB1 为上拉输入 ========== */
    /*
     * 为什么用上拉输入（GPIO_Mode_IPU）？
     *   - 编码器 A/B 相输出是"开路漏极"（Open Drain），需要上拉电阻才能输出高电平
     *   - 有两种选择：
     *     a. 外部上拉电阻（3.3KΩ 到 3.3V）
     *     b. 使用 STM32 内部上拉电阻（本代码采用）
     *   - 内部上拉电阻约 30~50KΩ，足够让 A/B 相在悬空时保持高电平
     * 
     * 上拉输入的特点：
     *   - 引脚悬空时，内部上拉到 VDD（3.3V），读到的电平 = 1
     *   - 外部短路到 GND 时，读到的电平 = 0
     *   - 编码器旋转时，A/B 相在 0 和 1 之间切换
     */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;      // 上拉输入（关键！）
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0 | GPIO_Pin_1;  // PB0 = A相, PB1 = B相
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 输入模式下，速度参数无效（可省略）
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    /* ========== 第3步：将 PB0/PB1 映射到 EXTI 中断线 ========== */
    /*
     * GPIO_EXTILineConfig() 配置 AFIO_EXTICR 寄存器
     * 参数：
     *   - GPIO_PortSourceGPIOx：选择 GPIO 端口（A/B/C/D/E）
     *   - GPIO_PinSourcex：选择引脚号（0~15）
     * 
     * 映射关系：
     *   - PB0 → EXTI_Line0（通过 AFIO_EXTICR[0] 的 [3:0] = 0001）
     *   - PB1 → EXTI_Line1（通过 AFIO_EXTICR[0] 的 [7:4] = 0001）
     * 
     * ⚠️ 注意：必须先映射，再配置 EXTI，否则 EXTI 不知道中断来自哪个 GPIO！
     */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource0);  // PB0 → EXTI_Line0
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource1);  // PB1 → EXTI_Line1
    
    /* ========== 第4步：配置 EXTI 中断线 ========== */
    /*
     * EXTI_InitTypeDef 成员说明：
     *   - EXTI_Line：指定要配置的中断线（0~19，其中 0~15 对应 GPIO）
     *   - EXTI_LineCmd：ENABLE = 使能该中断线
     *   - EXTI_Mode：EXTI_Mode_Interrupt（中断模式）或 EXTI_Mode_Event（事件模式）
     *     - 中断模式：触发后跳转到中断服务函数（NVIC 控制）
     *     - 事件模式：触发后产生脉冲信号给其它外设（比如 TIM、DMA），不产生中断
     *   - EXTI_Trigger：触发方式
     *     - EXTI_Trigger_Rising：上升沿触发
     *     - EXTI_Trigger_Falling：下降沿触发（本项目选用）
     *     - EXTI_Trigger_Rising_Falling：双边沿都触发
     * 
     * 为什么选择下降沿触发（Falling）？
     *   - 旋转编码器每格会产生 4 个边沿（A上升/A下降/B上升/B下降）
     *   - 只用下降沿可以减少中断次数（每格 2 次中断）
     *   - 也可以在下降沿时读另一相电平，判断方向
     */
    EXTI_InitTypeDef EXTI_InitStructure;
    EXTI_InitStructure.EXTI_Line    = EXTI_Line0 | EXTI_Line1;  // 同时配置 Line0 和 Line1
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;                    // 使能中断线
    EXTI_InitStructure.EXTI_Mode     = EXTI_Mode_Interrupt;     // 中断模式（不是事件模式）
    EXTI_InitStructure.EXTI_Trigger  = EXTI_Trigger_Falling;    // 下降沿触发
    EXTI_Init(&EXTI_InitStructure);
    
    /* ========== 第5步：配置 NVIC 中断优先级 ========== */
    /*
     * NVIC（嵌套向量中断控制器）负责：
     *   - 使能/禁用中断通道
     *   - 设置抢占优先级和子优先级
     *   - 当中断触发时，硬件自动跳转到对应的中断服务函数
     * 
     * 优先级分组（NVIC_PriorityGroupConfig）：
     *   - Group_0：0 位抢占，4 位子优先级（16 级子优先级）
     *   - Group_1：1 位抢占，3 位子优先级
     *   - Group_2：2 位抢占，2 位子优先级（本项目选用）
     *   - Group_3：3 位抢占，1 位子优先级
     *   - Group_4：4 位抢占，0 位子优先级
     * 
     * 本项目配置：
     *   - Group_2：2 位抢占（0~3），2 位子优先级（0~3）
     *   - EXTI0 抢占=1，子优先级=1
     *   - EXTI1 抢占=1，子优先级=2
     *   → 两个中断抢占优先级相同，不会互相抢占
     *   → 如果同时触发，子优先级高的 EXTI0 先执行
     */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    
    NVIC_InitTypeDef NVIC_InitStructure;
    
    /* 配置 EXTI0 中断通道（PB0 下降沿）*/
    NVIC_InitStructure.NVIC_IRQChannel          = EXTI0_IRQn;       // EXTI0 中断号
    NVIC_InitStructure.NVIC_IRQChannelCmd     = ENABLE;            // 使能该通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;      // 抢占优先级 = 1
    NVIC_InitStructure.NVIC_IRQChannelSubPriority       = 1;      // 子优先级 = 1
    NVIC_Init(&NVIC_InitStructure);
    
    /* 配置 EXTI1 中断通道（PB1 下降沿）*/
    NVIC_InitStructure.NVIC_IRQChannel          = EXTI1_IRQn;       // EXTI1 中断号
    NVIC_InitStructure.NVIC_IRQChannelCmd     = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;      // 抢占优先级 = 1（同级）
    NVIC_InitStructure.NVIC_IRQChannelSubPriority       = 2;      // 子优先级 = 2（低于 EXTI0）
    NVIC_Init(&NVIC_InitStructure);
    
    /* ========== 第6步：配置 PA4 为上拉输入（编码器 SW 按键）========== */
    /*
     * 编码器 SW 按键：按下时 PA4 接地（低电平），松开时内部上拉到 3.3V（高电平）
     * 
     * 为什么不用中断？
     *   - SW 按键是机械按键，有抖动（按下/松开时会产生 5~10ms 的抖动）
     *   - 中断中不宜做延时消抖（中断服务函数应该"快进快出"）
     *   - 所以 SW 按键采用"轮询 + 延时消抖"方式（在 main() 中调用 Encoder_SW_Pressed()）
     * 
     * 硬件连接：
     *   PA4 ───[按键]── GND
     *   按下 → PA4 = 0（低电平）
     *   松开 → PA4 = 1（内部上拉）
     */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;      // 上拉输入
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_4;        // PA4 = SW 按键
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/**
  * @brief   获取旋转编码器增量值（读取后自动清零）
  * @param   无
  * @retval  旋转增量值（正值=顺时针，负值=逆时针，0=没转动）
  * 
  * @"读取后清零"模式说明：
  *   - Encoder_Count 在 EXTI 中断中被修改（每次旋转 +1 或 -1）
  *   - main() 循环中调用 Encoder_Get() 读取累计值
  *   - 读取后，Encoder_Count 被清零，下次调用只返回"自上次读取以来的增量"
  *   
  *   这种模式的优点：
  *   - main() 不需要关心"绝对位置"，只需要关心"增量"
  *   - 适合"调节亮度"、"调节音量"等"相对变化"场景
  *   
  * @为什么不用"绝对位置"模式？
  *   - 绝对位置：Encoder_Count 一直累加，main() 需要记录"上一次的位置"
  *   - 增量模式：Encoder_Get() 自动做"差值计算"，main() 直接用返回值
  *   
  * @线程安全：
  *   - 虽然 Encoder_Count 在中断中被修改，但这里是"读取后清零"
  *   - 如果刚好在读取时被中断打断了，可能导致"丢步"（少算一次旋转）
  *   - 但本项目是"人手动旋转"，旋转速度很慢（< 10 格/秒）
  *   - 中断打打断的概率极低，即使偶尔丢一步，人眼也察觉不到
  *   - 如果要求绝对可靠，可以加 __disable_irq() / __enable_irq() 保护
  */
int16_t Encoder_Get(void)
{
    int16_t Temp;
    Temp = Encoder_Count;   // 读取当前计数值
    Encoder_Count = 0;       // 清零（"消费"模式）
    return Temp;               // 返回增量
}

/**
  * @brief   检测编码器 SW 按键是否按下（带消抖，轮询方式）
  * @param   无
  * @retval  1=按下，0=未按下
  * 
  * @检测原理：
  *   - SW 按键按下时，PA4 被拉到 GND（低电平，读到 0）
  *   - SW 按键松开时，PA4 被内部上拉到 3.3V（高电平，读到 1）
  *   - 所以："按下" = 读到 0
  *   
  * @为什么不在这里做消抖？
  *   - 本函数只在 main() 中被调用（轮询）
  *   - 消抖逻辑在调用者（main.c）中完成：
  *     if (Encoder_SW_Pressed()) {
  *         Delay_ms(20);                   // 延时消抖
  *         if (Encoder_SW_Pressed()) {...}   // 再次确认
  *     }
  *   
  * @返回值说明：
  *   - 返回值是"当前电平状态"，不是"边沿"
  *   - 如果按住不放，每次调用都返回 1（可能触发重复动作）
  *   - 调用者需要做"边沿检测"（上次=0，本次=1 → 刚按下）
  *   - 但本项目不需要边沿检测，因为"按下 SW"就是"开始倒计时"命令
  *     （即使按住不放，也只触发一次，因为 main() 中会用 while(Encoder_SW_Pressed()) 等待松开）
  */
uint8_t Encoder_SW_Pressed(void)
{
    /*
     * GPIO_ReadInputDataBit() 读取指定引脚的电平
     * 返回值：1 = 高电平，0 = 低电平
     * 
     * SW 按下时 PA4 = 0（低电平）
     * 所以：(GPIO_ReadInputDataBit(...) == 0) 表示"按下"
     * 返回值：1 = 按下，0 = 未按下
     */
    return (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0);
}

/**
  * @brief   EXTI0 中断服务函数（PB0 下降沿触发，处理 A 相边沿）
  * @note    此函数名必须和启动文件（startup_stm32f10x_md.s）中的中断向量表一致！
  *          如果函数名写错，中断触发时会跳转到"硬错误（HardFault）"死循环
  * 
  * @中断触发条件：
  *   - PB0（编码器 A 相）产生下降沿（从高电平变到低电平）
  *   
  * @方向判断逻辑：
  *   - 在 A 相下降沿时，读 B 相（PB1）的电平
  *   - 如果 B=0  → 逆时针（B 超前 A）→ Encoder_Count--
  *   - 如果 B=1  → 顺时针（A 超前 B）→ 不处理（留给 EXTI1 处理）
  *   
  * @为什么 B=0 时是逆时针？
  *   - 参考旋转编码器时序图：
  *     - 逆时针时，B 相超前 A 相 90°
  *     - A 下降沿时，B 相已经变低（B=0）
  *   - 顺时针时，A 相超前 B 相 90°
  *     - A 下降沿时，B 相还是高（B=1）
  *   
  * @注意：
  *   - 本代码采用"简化策略"：只在 A 下降沿处理逆时针，B 下降沿处理顺时针
  *   - 所以：A 下降沿 + B=1（顺时针）时，Encoder_Count 不变
  *              B 下降沿 + A=0（逆时针）时，Encoder_Count 不变
  *   - 这样每转一格，Encoder_Count 只变化一次（要么 +1，要么 -1）
  *   - 如果要求"每格变化两次"（更高分辨率），需要在两个边沿都判断方向
  */
void EXTI0_IRQHandler(void)
{
    /* 先确认确实是 EXTI_Line0 触发的中断（防止误触发）*/
    if (EXTI_GetITStatus(EXTI_Line0) == SET)
    {
        /*
         * 再次确认 A 相（PB0）确实是低电平
         * （防止电感干扰导致的误触发）
         */
        if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0) == 0)
        {
            /*
             * 读 B 相（PB1）的电平
             * B=0  → 逆时针 → Encoder_Count--
             * B=1  → 顺时针 → 不处理（留给 EXTI1 处理）
             */
            if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)
                Encoder_Count--;   // 逆时针：计数器减 1
        }
        
        /* ⚠️ 必须清除中断标志位，否则会一直触发中断！*/
        EXTI_ClearITPendingBit(EXTI_Line0);
    }
}

/**
  * @brief   EXTI1 中断服务函数（PB1 下降沿触发，处理 B 相边沿）
  * @note    同理，函数名必须和启动文件中的中断向量表一致
  * 
  * @中断触发条件：
  *   - PB1（编码器 B 相）产生下降沿
  *   
  * @方向判断逻辑：
  *   - 在 B 相下降沿时，读 A 相（PB0）的电平
  *   - 如果 A=0  → 顺时针（A 超前 B）→ Encoder_Count++
  *   - 如果 A=1  → 逆时针（B 超前 A）→ 不处理（留给 EXTI0 处理）
  *   
  * @为什么 A=0 时是顺时针？
  *   - 顺时针时，A 相超前 B 相 90°
  *   - B 下降沿时，A 相已经变低（A=0）
  *   - 逆时针时，B 相超前 A 相 90°
  *   - B 下降沿时，A 相还是高（A=1）
  */
void EXTI1_IRQHandler(void)
{
    /* 确认是 EXTI_Line1 触发的中断 */
    if (EXTI_GetITStatus(EXTI_Line1) == SET)
    {
        /* 再次确认 B 相（PB1）确实是低电平 */
        if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)
        {
            /*
             * 读 A 相（PB0）的电平
             * A=0  → 顺时针 → Encoder_Count++
             * A=1  → 逆时针 → 不处理（留给 EXTI0 处理）
             */
            if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0) == 0)
                Encoder_Count++;   // 顺时针：计数器加 1
        }
        
        /* 清除中断标志位 */
        EXTI_ClearITPendingBit(EXTI_Line1);
    }
}
