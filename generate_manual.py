"""
智能台灯项目 - 使用手册生成脚本（简化版）
生成包含接线图和使用说明的Word文档
"""

from docx import Document
from docx.shared import Inches, Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement
import os

def set_cell_background(cell, color_hex):
    """设置单元格背景色"""
    tc = cell._tc
    tcPr = tc.get_or_add_tcPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:val'), 'clear')
    shd.set(qn('w:color'), 'auto')
    shd.set(qn('w:fill'), color_hex)
    tcPr.append(shd)

def create_manual():
    """创建使用手册"""
    doc = Document()
    
    # 设置文档默认字体（中文）
    style = doc.styles['Normal']
    style.font.name = '微软雅黑'
    style.element.rPr.rFonts.set(qn('w:eastAsia'), '微软雅黑')
    style.font.size = Pt(11)
    
    # ========== 封面 ==========
    title = doc.add_paragraph()
    title.alignment = WD_ALIGN_PARAGRAPH.CENTER
    title.paragraph_format.space_before = Pt(120)
    run = title.add_run('智能台灯项目\n使用手册')
    run.font.size = Pt(36)
    run.font.bold = True
    run.font.color.rgb = RGBColor(0, 51, 102)
    
    subtitle = doc.add_paragraph()
    subtitle.alignment = WD_ALIGN_PARAGRAPH.CENTER
    subtitle.paragraph_format.space_before = Pt(30)
    run = subtitle.add_run('STM32F103C8T6 综合设计项目')
    run.font.size = Pt(18)
    run.font.color.rgb = RGBColor(100, 100, 100)
    
    info = doc.add_paragraph()
    info.alignment = WD_ALIGN_PARAGRAPH.CENTER
    info.paragraph_format.space_before = Pt(60)
    run = info.add_run('版本：v1.0\n日期：2026-06-11\n作者：杰哥')
    run.font.size = Pt(14)
    run.font.color.rgb = RGBColor(80, 80, 80)
    
    doc.add_page_break()
    
    # ========== 目录 ==========
    heading = doc.add_heading('目录', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    toc_items = [
        '1. 项目简介',
        '2. 功能介绍',
        '3. 硬件准备',
        '4. 硬件连接',
        '5. 使用指南',
        '6. 操作说明',
        '7. 常见问题',
        '8. 注意事项'
    ]
    
    for item in toc_items:
        p = doc.add_paragraph(item)
        p.paragraph_format.space_after = Pt(8)
        p.paragraph_format.left_indent = Cm(0.5)
    
    doc.add_page_break()
    
    # ========== 1. 项目简介 ==========
    heading = doc.add_heading('1. 项目简介', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    p = doc.add_paragraph(
        '本项目是一款基于 STM32F103C8T6 微控制器的智能台灯系统，集成了自动调光、'
        '手动调光和番茄钟三大功能。通过 OLED 显示屏实时显示当前状态，使用旋转编码器 '
        '和按键进行人机交互，实现智能化的灯光控制体验。'
    )
    p.paragraph_format.space_after = Pt(12)
    
    # 项目特点
    p = doc.add_paragraph()
    p.add_run('项目特点：').bold = True
    
    features = [
        '✓ 三种工作模式：自动调光、手动调光、番茄钟模式',
        '✓ PWM 无级调光：100 级亮度调节，平滑无闪烁',
        '✓ 光敏自动调光：根据环境光线自动调节亮度',
        '✓ 番茄钟功能：倒计时提醒，提高工作/学习效率',
        '✓ OLED 实时显示：直观显示当前模式和状态',
        '✓ 旋转编码器控制：操作便捷，手感良好'
    ]
    for feature in features:
        doc.add_paragraph(feature, style='List Bullet')
    
    doc.add_page_break()
    
    # ========== 2. 功能介绍 ==========
    heading = doc.add_heading('2. 功能介绍', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    # 2.1 自动调光模式
    h2 = doc.add_heading('2.1 自动调光模式', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    p = doc.add_paragraph(
        '在此模式下，系统通过光敏传感器实时检测环境光线强度，自动调节 LED 台灯的亮度。'
        '当环境光线较暗时，LED 自动变亮；当环境光线较亮时，LED 自动变暗。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    for spec in ['光敏传感器：使用 5516 光敏电阻，AO 输出接 ADC',
                 '调光算法：分段映射算法，暗/亮环境差异明显',
                 'PWM 频率：1 KHz，无可见闪烁',
                 '亮度范围：0% ~ 100%，共 100 级']:
        doc.add_paragraph(spec)
    
    # 2.2 手动调光模式
    h2 = doc.add_heading('2.2 手动调光模式', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    p = doc.add_paragraph(
        '在此模式下，用户可以通过旋转编码器手动调节 LED 台灯的亮度。'
        '顺时针旋转增加亮度，逆时针旋转降低亮度。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    for spec in ['控制方式：旋转编码器（EC11）',
                 '调节步进：每次旋转 ±5 级亮度',
                 '亮度范围：0% ~ 100%',
                 '操作手感：旋转时有明确的刻度感']:
        doc.add_paragraph(spec)
    
    # 2.3 番茄钟模式
    h2 = doc.add_heading('2.3 番茄钟模式', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    p = doc.add_paragraph(
        '番茄钟（Pomodoro）是一种时间管理方法。在此模式下，用户可以设置倒计时时间（1~60 分钟），'
        '倒计时结束后，LED 会闪烁并触发蜂鸣器提醒。适合用于工作/学习的时间管理。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    for spec in ['时间设置：1 ~ 60 分钟，旋转编码器调节',
                 '倒计时显示：OLED 显示剩余时间（分:秒）',
                 '提醒方式：LED 闪烁 5 次 + 蜂鸣器响 5 次',
                 '操作方式：按键开始/取消倒计时']:
        doc.add_paragraph(spec)
    
    doc.add_page_break()
    
    # ========== 3. 硬件准备 ==========
    heading = doc.add_heading('3. 硬件准备', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    p = doc.add_paragraph()
    p.add_run('所需硬件清单：').bold = True
    p.paragraph_format.space_before = Pt(12)
    
    # 创建硬件清单表格
    table = doc.add_table(rows=10, cols=3)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    # 表头
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = '序号'
    hdr_cells[1].text = '硬件名称'
    hdr_cells[2].text = '数量'
    
    for i, cell in enumerate(hdr_cells):
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    # 数据行
    items = [
        ('1', 'STM32F103C8T6 最小系统板', '1'),
        ('2', 'OLED 显示屏（I2C 接口，0.96寸）', '1'),
        ('3', 'LED 台灯模块（带驱动电路）', '1'),
        ('4', '光敏传感器模块（5516 光敏电阻）', '1'),
        ('5', '旋转编码器（EC11，带按键）', '1'),
        ('6', '按键模块', '1'),
        ('7', '蜂鸣器模块（有源/无源均可）', '1'),
        ('8', '杜邦线（公对母、母对母）', '若干'),
        ('9', 'USB 转串口模块（用于程序下载）', '1'),
    ]
    
    for i, (no, name, qty) in enumerate(items, 1):
        cells = table.rows[i].cells
        cells[0].text = no
        cells[1].text = name
        cells[2].text = qty
        for cell in cells:
            for paragraph in cell.paragraphs:
                paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    
    # 添加说明
    p = doc.add_paragraph()
    p.add_run('\n说明：').bold = True
    p.paragraph_format.space_before = Pt(12)
    
    for note in ['• LED 台灯模块需要带驱动电路（三极管 S8050 或 MOS 管 IRLZ44N）',
                 '• 光敏传感器模块需要有 AO（模拟输出）接口',
                 '• 旋转编码器选用 EC11 型号（带按键功能）',
                 '• 蜂鸣器可以使用有源蜂鸣器（简单的 ON/OFF 控制）']:
        p = doc.add_paragraph(note)
        for run in p.runs:
            run.font.size = Pt(10)
            run.font.color.rgb = RGBColor(80, 80, 80)
    
    doc.add_page_break()
    
    # ========== 4. 硬件连接 ==========
    heading = doc.add_heading('4. 硬件连接', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    p = doc.add_paragraph(
        '本章节详细说明各个元器件与 STM32 开发板的连接方式。'
        '请务必在断电状态下进行接线，避免短路损坏硬件。'
    )
    p.paragraph_format.space_after = Pt(12)
    
    # 插入接线图
    img_path = r'C:\Users\ASUS\OneDrive\Desktop\智能台灯项目\接线图.png'
    if os.path.exists(img_path):
        doc.add_picture(img_path, width=Inches(6.0))
        p = doc.add_paragraph('（以上为智能台灯项目接线示意图）')
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.runs[0].font.size = Pt(10)
        p.runs[0].font.color.rgb = RGBColor(100, 100, 100)
    
    # 4.1 引脚分配总览
    h2 = doc.add_heading('4.1 引脚分配总览', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    # 创建引脚分配表格
    table = doc.add_table(rows=9, cols=4)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    # 表头
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = '序号'
    hdr_cells[1].text = 'STM32 引脚'
    hdr_cells[2].text = '连接器件'
    hdr_cells[3].text = '功能说明'
    
    for cell in hdr_cells:
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    # 数据行
    pin_data = [
        ('1', 'PA0', 'LED 台灯', 'TIM2_CH1 PWM 输出，控制 LED 亮度'),
        ('2', 'PA1', '光敏传感器 AO', 'ADC1_CH1，读取光敏传感器模拟值'),
        ('3', 'PA2', '按键模块', 'GPIO 输入，模式切换/番茄钟控制'),
        ('4', 'PB0', '编码器 A 相', 'EXTI0 中断，检测旋转方向'),
        ('5', 'PB1', '编码器 B 相', 'EXTI1 中断，检测旋转方向'),
        ('6', 'PB8', 'OLED SCL', '软件 I2C 时钟线'),
        ('7', 'PB9', 'OLED SDA', '软件 I2C 数据线'),
        ('8', 'PB15', '蜂鸣器', 'GPIO 输出，番茄钟提醒'),
    ]
    
    for i, (no, pin, device, func) in enumerate(pin_data, 1):
        cells = table.rows[i].cells
        cells[0].text = no
        cells[1].text = pin
        cells[2].text = device
        cells[3].text = func
        for j, cell in enumerate(cells):
            for paragraph in cell.paragraphs:
                if j <= 2:
                    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
                if j == 1:  # 引脚名列加粗和蓝色
                    for run in paragraph.runs:
                        run.bold = True
                        run.font.color.rgb = RGBColor(0, 0, 255)
    
    doc.add_paragraph()
    
    # 4.2 详细接线说明
    h2 = doc.add_heading('4.2 详细接线说明', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    # OLED 显示屏
    h3 = doc.add_heading('（1）OLED 显示屏（I2C 接口）', level=3)
    if h3.runs:
        h3.runs[0].font.color.rgb = RGBColor(0, 153, 0)
    
    oled_pins = [
        ('VCC', '3.3V', '电源正极'),
        ('GND', 'GND', '电源地'),
        ('SCL', 'PB8', 'I2C 时钟线'),
        ('SDA', 'PB9', 'I2C 数据线'),
    ]
    table = doc.add_table(rows=len(oled_pins)+1, cols=3)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = 'OLED 引脚'
    hdr_cells[1].text = 'STM32 引脚'
    hdr_cells[2].text = '说明'
    for cell in hdr_cells:
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    for i, (o_pin, s_pin, desc) in enumerate(oled_pins, 1):
        cells = table.rows[i].cells
        cells[0].text = o_pin
        cells[1].text = s_pin
        cells[2].text = desc
        for cell in cells:
            for paragraph in cell.paragraphs:
                paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    
    doc.add_paragraph()
    
    # LED 台灯
    h3 = doc.add_heading('（2）LED 台灯模块', level=3)
    if h3.runs:
        h3.runs[0].font.color.rgb = RGBColor(0, 153, 0)
    
    p = doc.add_paragraph(
        'LED 台灯模块需要通过三极管或 MOS 管驱动，因为 STM32 的 GPIO 输出电流有限（最大 25mA），'
        '无法直接驱动大功率 LED。推荐使用 S8050 三极管或 IRLZ44N MOS 管搭建驱动电路。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    led_pins = [
        ('LED 驱动模块 IN', 'PA0', 'PWM 信号输入'),
        ('LED 驱动模块 VCC', '3.3V/5V', '电源正极（根据模块决定）'),
        ('LED 驱动模块 GND', 'GND', '电源地'),
    ]
    table = doc.add_table(rows=len(led_pins)+1, cols=3)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = 'LED 模块引脚'
    hdr_cells[1].text = 'STM32 引脚'
    hdr_cells[2].text = '说明'
    for cell in hdr_cells:
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    for i, (l_pin, s_pin, desc) in enumerate(led_pins, 1):
        cells = table.rows[i].cells
        cells[0].text = l_pin
        cells[1].text = s_pin
        cells[2].text = desc
        for cell in cells:
            for paragraph in cell.paragraphs:
                paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    
    doc.add_paragraph()
    
    # 光敏传感器
    h3 = doc.add_heading('（3）光敏传感器模块（5516）', level=3)
    if h3.runs:
        h3.runs[0].font.color.rgb = RGBColor(0, 153, 0)
    
    p = doc.add_paragraph(
        '光敏传感器模块通常有 4 个引脚：VCC、GND、DO、AO。本项目只使用 AO（模拟输出）引脚，'
        'DO（数字输出）引脚不需要连接。AO 输出的是 0~3.3V 的模拟电压，随光照强度变化。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    light_pins = [
        ('VCC', '3.3V', '电源正极'),
        ('GND', 'GND', '电源地'),
        ('AO', 'PA1', '模拟输出，接 ADC1_CH1'),
        ('DO', '不连接', '数字输出，本项目未使用'),
    ]
    table = doc.add_table(rows=len(light_pins)+1, cols=3)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = '光敏模块引脚'
    hdr_cells[1].text = 'STM32 引脚'
    hdr_cells[2].text = '说明'
    for cell in hdr_cells:
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    for i, (l_pin, s_pin, desc) in enumerate(light_pins, 1):
        cells = table.rows[i].cells
        cells[0].text = l_pin
        cells[1].text = s_pin
        cells[2].text = desc
        for cell in cells:
            for paragraph in cell.paragraphs:
                paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    
    doc.add_paragraph()
    
    # 旋转编码器
    h3 = doc.add_heading('（4）旋转编码器（EC11）', level=3)
    if h3.runs:
        h3.runs[0].font.color.rgb = RGBColor(0, 153, 0)
    
    p = doc.add_paragraph(
        'EC11 旋转编码器有 5 个引脚：A、B、SW、VCC、GND。A 和 B 是旋转编码信号，'
        'SW 是按键信号（本项目未使用，改为 PA2 按键控制番茄钟）。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    enc_pins = [
        ('A 相', 'PB0', '编码器 A 相信号，接 EXTI0 中断'),
        ('B 相', 'PB1', '编码器 B 相信号，接 EXTI1 中断'),
        ('SW', '不连接', '按键信号，本项目未使用'),
        ('VCC', '3.3V', '电源正极'),
        ('GND', 'GND', '电源地'),
    ]
    table = doc.add_table(rows=len(enc_pins)+1, cols=3)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = '编码器引脚'
    hdr_cells[1].text = 'STM32 引脚'
    hdr_cells[2].text = '说明'
    for cell in hdr_cells:
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    for i, (e_pin, s_pin, desc) in enumerate(enc_pins, 1):
        cells = table.rows[i].cells
        cells[0].text = e_pin
        cells[1].text = s_pin
        cells[2].text = desc
        for cell in cells:
            for paragraph in cell.paragraphs:
                paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    
    doc.add_paragraph()
    
    # 按键模块
    h3 = doc.add_heading('（5）按键模块', level=3)
    if h3.runs:
        h3.runs[0].font.color.rgb = RGBColor(0, 153, 0)
    
    p = doc.add_paragraph(
        '按键模块需要一个，接在 PA2 引脚。按键一端接 PA2，另一端接 GND。'
        'PA2 配置为上拉输入，按下时 PA2 被拉低到 GND（低电平）。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    btn_pins = [
        ('按键一端', 'PA2', 'GPIO 输入，上拉'),
        ('按键另一端', 'GND', '按下时接地'),
    ]
    table = doc.add_table(rows=len(btn_pins)+1, cols=3)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = '按键引脚'
    hdr_cells[1].text = 'STM32 引脚'
    hdr_cells[2].text = '说明'
    for cell in hdr_cells:
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    for i, (b_pin, s_pin, desc) in enumerate(btn_pins, 1):
        cells = table.rows[i].cells
        cells[0].text = b_pin
        cells[1].text = s_pin
        cells[2].text = desc
        for cell in cells:
            for paragraph in cell.paragraphs:
                paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    
    doc.add_paragraph()
    
    # 蜂鸣器
    h3 = doc.add_heading('（6）蜂鸣器模块', level=3)
    if h3.runs:
        h3.runs[0].font.color.rgb = RGBColor(0, 153, 0)
    
    p = doc.add_paragraph(
        '蜂鸣器模块接在 PB15 引脚。使用有源蜂鸣器时，PB15 输出低电平触发；'
        '使用无源蜂鸣器时，需要输出 PWM 信号才能发声。本项目使用有源蜂鸣器，控制简单。'
    )
    p.paragraph_format.space_after = Pt(8)
    
    buzzer_pins = [
        ('VCC', '3.3V/5V', '电源正极（根据蜂鸣器电压决定）'),
        ('GND', 'GND', '电源地'),
        ('I/O 或 IN', 'PB15', '控制信号输入'),
    ]
    table = doc.add_table(rows=len(buzzer_pins)+1, cols=3)
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    
    hdr_cells = table.rows[0].cells
    hdr_cells[0].text = '蜂鸣器引脚'
    hdr_cells[1].text = 'STM32 引脚'
    hdr_cells[2].text = '说明'
    for cell in hdr_cells:
        for paragraph in cell.paragraphs:
            for run in paragraph.runs:
                run.bold = True
                run.font.color.rgb = RGBColor(255, 255, 255)
        set_cell_background(cell, '4472C4')
    
    for i, (b_pin, s_pin, desc) in enumerate(buzzer_pins, 1):
        cells = table.rows[i].cells
        cells[0].text = b_pin
        cells[1].text = s_pin
        cells[2].text = desc
        for cell in cells:
            for paragraph in cell.paragraphs:
                paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    
    doc.add_page_break()
    
    # ========== 5. 使用指南 ==========
    heading = doc.add_heading('5. 使用指南', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    # 5.1 上电启动
    h2 = doc.add_heading('5.1 上电启动', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    steps = [
        '确认所有接线正确无误（参考第 4 章）。',
        '将 STM32 开发板通过 USB 线连接到电脑，或者接通电源。',
        '按下开发板的 RESET 按键，系统上电启动。',
        'OLED 屏幕会显示 "Smart Lamp v1.0"，停留 1 秒后进入主界面。',
        '默认进入"自动调光模式"。',
    ]
    
    for i, step in enumerate(steps, 1):
        p = doc.add_paragraph()
        p.add_run(f'{i}. ').bold = True
        p.add_run(step)
    
    doc.add_paragraph()
    
    # 5.2 OLED 显示说明
    h2 = doc.add_heading('5.2 OLED 显示说明', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    display_info = [
        ('自动调光模式', ['Mode: Auto', 'Bright: xxx%', 'Light: xxxx']),
        ('手动调光模式', ['Mode: Manual', 'Bright: xxx%', 'Turn knob to', 'adjust']),
        ('番茄钟设置态', ['Pomodoro Setting', 'Time: xx min', 'K:Start']),
        ('番茄钟运行态', ['Mode: Pomodoro', 'Time: xx:xx', 'K:Cancel']),
    ]
    
    for mode, lines in display_info:
        p = doc.add_paragraph()
        p.add_run(mode + '：').bold = True
        for line in lines:
            p = doc.add_paragraph('  ' + line)
            p.paragraph_format.left_indent = Cm(1.5)
    
    doc.add_page_break()
    
    # ========== 6. 操作说明 ==========
    heading = doc.add_heading('6. 操作说明', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    # 6.1 模式切换
    h2 = doc.add_heading('6.1 模式切换（按键 PA2）', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    p = doc.add_paragraph(
        '在"自动调光模式"或"手动调光模式"下，短按按键（PA2）可以切换工作模式。'
        '模式切换顺序为：自动调光 → 手动调光 → 番茄钟 → 自动调光...（循环切换）'
    )
    p.paragraph_format.space_after = Pt(12)
    
    # 6.2 自动调光模式操作
    h2 = doc.add_heading('6.2 自动调光模式操作', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    p = doc.add_paragraph('在此模式下，无需人工操作，系统会自动根据环境光线调节 LED 亮度。')
    p = doc.add_paragraph('实验方法：用手遮挡光敏传感器，观察 LED 是否变亮；移开手，观察 LED 是否变暗。')
    p.paragraph_format.space_after = Pt(12)
    
    # 6.3 手动调光模式操作
    h2 = doc.add_heading('6.3 手动调光模式操作', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    p = doc.add_paragraph('在此模式下，通过旋转编码器调节 LED 亮度：')
    for i, op in enumerate(['顺时针旋转：亮度增加（每次 +5 级）',
                            '逆时针旋转：亮度降低（每次 -5 级）',
                            '亮度范围：0%（熄灭）~ 100%（最亮）'], 1):
        doc.add_paragraph(f'{i}. {op}', style='List Number')
    
    doc.add_paragraph()
    
    # 6.4 番茄钟模式操作
    h2 = doc.add_heading('6.4 番茄钟模式操作', level=2)
    if h2.runs:
        h2.runs[0].font.color.rgb = RGBColor(0, 102, 204)
    
    p = doc.add_paragraph('番茄钟模式有两个子状态：设置态和运行状态。')
    p.add_run('番茄钟模式有两个子状态：设置态和运行状态。').bold = True
    
    # 设置态
    p = doc.add_paragraph()
    p.add_run('（1）设置态（Pomodoro Setting）').bold = True
    
    p = doc.add_paragraph('在此状态下，可以设置番茄钟的倒计时时间：')
    for i, op in enumerate(['旋转编码器：调节倒计时时间（1~60 分钟）',
                            '按下按键（PA2）：开始倒计时，进入运行状态'], 1):
        doc.add_paragraph(f'{i}. {op}', style='List Number')
    
    doc.add_paragraph()
    
    # 运行状态
    p = doc.add_paragraph()
    p.add_run('（2）运行状态（Pomodoro Running）').bold = True
    
    p = doc.add_paragraph('在此状态下，倒计时正在运行：')
    for i, op in enumerate(['OLED 显示剩余时间（格式：分:秒）',
                            'LED 保持当前亮度常亮',
                            '按下按键（PA2）：取消倒计时，回到设置态',
                            '倒计时结束：LED 闪烁 5 次 + 蜂鸣器响 5 次，然后回到设置态'], 1):
        doc.add_paragraph(f'{i}. {op}', style='List Number')
    
    doc.add_page_break()
    
    # ========== 7. 常见问题 ==========
    heading = doc.add_heading('7. 常见问题', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    faq_items = [
        ('Q1: OLED 屏幕不亮，或者显示乱码？',
         'A: 检查 OLED 的接线是否正确，特别是 SCL（PB8）和 SDA（PB9）是否接反。'
         '另外确认 OLED 的地址是否正确（通常是 0x78 或 0x7A）。'),
        
        ('Q2: LED 不亮，或者亮度不变？',
         'A: 检查 LED 驱动电路是否正确。PA0 输出的是 PWM 信号，需要通过三极管或 MOS 管驱动 LED。'
         '另外检查 PA0 是否配置正确（复用推挽输出）。'),
        
        ('Q3: 光敏传感器没有反应？',
         'A: 检查光敏传感器 AO 引脚是否接到 PA1。另外，光敏传感器的灵敏度可以通过模块上的电位器调节。'
         '可以尝试用手遮挡和移开来测试。'),
        
        ('Q4: 旋转编码器调节方向反了？',
         'A: 这是软件逻辑问题。如果觉得方向反了，可以修改 Encoder.c 中的方向判断逻辑，'
         '或者将编码器的 A 相和 B 相接线互换。'),
        
        ('Q5: 按键没有反应？',
         'A: 检查按键的接线。按键一端接 PA2，另一端必须接 GND（不能接 VCC！）。'
         'PA2 配置为上拉输入，按下时应该被拉低到 GND。'),
        
        ('Q6: 烧录程序后没有现象？',
         'A: 检查 Keil 的调试器配置是否正确（应该使用 ST-Link）。'
         '另外检查芯片型号是否选择正确（STM32F103C8T6）。'),
        
        ('Q7: 番茄钟倒计时结束后没有提醒？',
         'A: 检查蜂鸣器是否接好（PB15）。另外检查蜂鸣器是有源还是无源，'
         '有源蜂鸣器直接输出高/低电平即可，无源蜂鸣器需要 PWM 驱动。'),
    ]
    
    for q, a in faq_items:
        p = doc.add_paragraph()
        p.add_run(q).bold = True
        p.runs[0].font.color.rgb = RGBColor(0, 0, 128)
        
        p = doc.add_paragraph(a)
        p.paragraph_format.space_after = Pt(12)
    
    doc.add_page_break()
    
    # ========== 8. 注意事项 ==========
    heading = doc.add_heading('8. 注意事项', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    warnings = [
        ('⚠ 接线安全',
         '• 请在断电状态下进行接线，避免短路损坏硬件。\n'
         '• 确认电源极性正确（VCC 接 VCC，GND 接 GND），不要接反。\n'
         '• 使用杜邦线时，确保接触良好，避免虚接。'),
        
        ('⚠ 电源要求',
         '• STM32 的 IO 口电压是 3.3V，不要直接接入 5V 信号（会损坏 IO 口）。\n'
         '• 如果使用 5V 的传感器模块，需要确认其 AO 输出是否是 3.3V 电平（大部分模块是兼容的）。\n'
         '• LED 驱动电路如果需要较大电流，请使用外部电源供电。'),
        
        ('⚠ 调试建议',
         '• 初次使用时，建议先用最简单的功能测试（比如点亮 LED），确认硬件正常后再逐步添加功能。\n'
         '• 使用串口打印调试信息（如果需要），可以帮助定位问题。\n'
         '• 遇到问题时应一步步排查，从最简单的开始（比如 OLED 是否能正常显示）。'),
        
        ('⚠ 代码修改',
         '• 如果需要修改代码，建议先备份原文件。\n'
         '• 修改引脚定义时，需要同时修改硬件接线和软件代码，两者必须一致。\n'
         '• 修改后记得重新编译并烧录到开发板。'),
    ]
    
    for title, content in warnings:
        p = doc.add_paragraph()
        p.add_run(title).bold = True
        p.runs[0].font.color.rgb = RGBColor(255, 0, 0)
        p.runs[0].font.size = Pt(12)
        
        p = doc.add_paragraph(content)
        p.paragraph_format.space_after = Pt(12)
    
    # ========== 附录：引脚定义图说明 ==========
    doc.add_page_break()
    heading = doc.add_heading('附录：STM32F103C8T6 引脚定义', level=1)
    if heading.runs:
        heading.runs[0].font.color.rgb = RGBColor(0, 51, 102)
        heading.runs[0].font.size = Pt(20)
    
    p = doc.add_paragraph(
        '本项目使用的引脚均为 GPIO 通用功能或定时器/ADC 功能，未使用 JTAG/SWD 调试引脚，'
        '因此不需要重映射或关闭 JTAG 功能。\n\n'
        '使用的引脚清单：\n'
        '  - PA0: TIM2_CH1 (复用功能)\n'
        '  - PA1: ADC1_IN1 (模拟输入)\n'
        '  - PA2: GPIO_Input (上拉输入)\n'
        '  - PB0: GPIO_Input (上拉输入，EXTI0)\n'
        '  - PB1: GPIO_Input (上拉输入，EXTI1)\n'
        '  - PB8: GPIO_Output (软件 I2C SCL)\n'
        '  - PB9: GPIO_Output (软件 I2C SDA)\n'
        '  - PB15: GPIO_Output (蜂鸣器控制)\n\n'
        '以上引脚均可安全使用，无引脚冲突。'
    )
    p.paragraph_format.space_after = Pt(12)
    
    # 保存文档
    output_path = r'C:\Users\ASUS\OneDrive\Desktop\智能台灯项目\智能台灯使用手册.docx'
    doc.save(output_path)
    print(f'使用手册已生成：{output_path}')
    return output_path

if __name__ == '__main__':
    create_manual()
