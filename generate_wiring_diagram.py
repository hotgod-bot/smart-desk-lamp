"""
生成智能台灯项目的接线图
"""

from PIL import Image, ImageDraw, ImageFont
import os

def create_wiring_diagram():
    """创建接线图"""
    # 创建画布（白色背景）
    width, height = 1200, 800
    image = Image.new('RGB', (width, height), 'white')
    draw = ImageDraw.Draw(image)
    
    # 定义颜色
    stm32_color = (0, 51, 102)  # 深蓝色
    oled_color = (0, 102, 204)   # 蓝色
    led_color = (255, 153, 0)     # 橙色
    sensor_color = (0, 153, 0)    # 绿色
    encoder_color = (153, 0, 153)  # 紫色
    btn_color = (204, 102, 0)     # 棕色
    buzzer_color = (255, 0, 0)    # 红色
    line_color = (100, 100, 100)   # 灰色
    
    try:
        # 尝试加载中文字体
        font = ImageFont.truetype("msyh.ttc", 16)
        font_title = ImageFont.truetype("msyh.ttc", 20)
    except:
        # 如果失败，使用默认字体
        font = ImageFont.load_default()
        font_title = ImageFont.load_default()
    
    # 绘制标题
    title = "智能台灯项目 - 接线图"
    draw.text((width//2 - 150, 20), title, fill=stm32_color, font=font_title)
    
    # 绘制STM32芯片（中间）
    stm32_x, stm32_y = 500, 300
    stm32_w, stm32_h = 200, 300
    
    # 芯片主体
    draw.rectangle([stm32_x, stm32_y, stm32_x + stm32_w, stm32_y + stm32_h], 
                   outline=stm32_color, width=3, fill=(240, 248, 255))
    
    # 芯片标签
    draw.text((stm32_x + 30, stm32_y - 30), "STM32F103C8T6", fill=stm32_color, font=font)
    
    # 绘制引脚标签（左侧）
    left_pins = [
        (stm32_x, stm32_y + 50, "PB9", "OLED SDA"),
        (stm32_x, stm32_y + 90, "PB8", "OLED SCL"),
        (stm32_x, stm32_y + 170, "PB1", "ENC B"),
        (stm32_x, stm32_y + 210, "PB0", "ENC A"),
        (stm32_x, stm32_y + 250, "PA2", "KEY"),
    ]
    
    for x, y, pin, func in left_pins:
        draw.text((x - 120, y - 8), f"{pin}\n({func})", fill=stm32_color, font=font)
        draw.line([(x - 10, y), (x, y)], fill=line_color, width=2)
    
    # 绘制引脚标签（右侧）
    right_pins = [
        (stm32_x + stm32_w, stm32_y + 50, "PB15", "Buzzer"),
        (stm32_x + stm32_w, stm32_y + 90, "PA1", "Light SEN"),
        (stm32_x + stm32_w, stm32_y + 170, "PA0", "LED PWM"),
    ]
    
    for x, y, pin, func in right_pins:
        draw.text((x + 20, y - 8), f"{pin}\n({func})", fill=stm32_color, font=font)
        draw.line([(x, y), (x + 10, y)], fill=line_color, width=2)
    
    # 绘制OLED显示屏（左上）
    oled_x, oled_y = 100, 100
    draw.rectangle([oled_x, oled_y, oled_x + 150, oled_y + 80], 
                   outline=oled_color, width=2, fill=(230, 242, 255))
    draw.text((oled_x + 20, oled_y + 25), "OLED Display", fill=oled_color, font=font)
    draw.text((oled_x + 10, oled_y - 20), "I2C Interface", fill=oled_color, font=font)
    
    # OLED连接线
    draw.line([(oled_x + 150, oled_y + 20), (stm32_x - 10, stm32_y + 50)], 
               fill=oled_color, width=2)
    draw.text(((oled_x + 150 + stm32_x - 10)//2 - 40, (oled_y + 20 + stm32_y + 50)//2 - 10), 
               "PB9 SDA", fill=oled_color, font=font)
    
    draw.line([(oled_x + 150, oled_y + 60), (stm32_x - 10, stm32_y + 90)], 
               fill=oled_color, width=2)
    draw.text(((oled_x + 150 + stm32_x - 10)//2 - 40, (oled_y + 60 + stm32_y + 90)//2), 
               "PB8 SCL", fill=oled_color, font=font)
    
    # 绘制LED台灯（右上）
    led_x, led_y = 950, 100
    draw.rectangle([led_x, led_y, led_x + 150, led_y + 80], 
                   outline=led_color, width=2, fill=(255, 240, 220))
    draw.text((led_x + 30, led_y + 25), "LED Lamp", fill=led_color, font=font)
    draw.text((led_x + 10, led_y - 20), "PWM Control", fill=led_color, font=font)
    
    # LED连接线
    draw.line([(led_x, led_y + 40), (stm32_x + stm32_w + 10, stm32_y + 170)], 
               fill=led_color, width=2)
    draw.text(((led_x + stm32_x + stm32_w + 10)//2 - 30, (led_y + 40 + stm32_y + 170)//2), 
               "PA0 PWM", fill=led_color, font=font)
    
    # 绘制光敏传感器（右中）
    sensor_x, sensor_y = 950, 300
    draw.rectangle([sensor_x, sensor_y, sensor_x + 150, sensor_y + 80], 
                   outline=sensor_color, width=2, fill=(220, 255, 220))
    draw.text((sensor_x + 20, sensor_y + 25), "Light Sensor", fill=sensor_color, font=font)
    draw.text((sensor_x + 10, sensor_y - 20), "5516 LDR", fill=sensor_color, font=font)
    
    # 光敏传感器连接线
    draw.line([(sensor_x, sensor_y + 40), (stm32_x + stm32_w + 10, stm32_y + 90)], 
               fill=sensor_color, width=2)
    draw.text(((sensor_x + stm32_x + stm32_w + 10)//2 - 30, (sensor_y + 40 + stm32_y + 90)//2), 
               "PA1 ADC", fill=sensor_color, font=font)
    
    # 绘制旋转编码器（左下）
    enc_x, enc_y = 100, 500
    draw.rectangle([enc_x, enc_y, enc_x + 150, enc_y + 80], 
                   outline=encoder_color, width=2, fill=(245, 230, 255))
    draw.text((enc_x + 10, enc_y + 25), "Rotary Encoder", fill=encoder_color, font=font)
    draw.text((enc_x + 20, enc_y - 20), "EC11", fill=encoder_color, font=font)
    
    # 编码器连接线
    draw.line([(enc_x + 150, enc_y + 20), (stm32_x - 10, stm32_y + 210)], 
               fill=encoder_color, width=2)
    draw.text(((enc_x + 150 + stm32_x - 10)//2 - 40, (enc_y + 20 + stm32_y + 210)//2 - 10), 
               "PB0 A", fill=encoder_color, font=font)
    
    draw.line([(enc_x + 150, enc_y + 60), (stm32_x - 10, stm32_y + 170)], 
               fill=encoder_color, width=2)
    draw.text(((enc_x + 150 + stm32_x - 10)//2 - 40, (enc_y + 60 + stm32_y + 170)//2), 
               "PB1 B", fill=encoder_color, font=font)
    
    # 绘制按键（左下第二）
    btn_x, btn_y = 100, 650
    draw.rectangle([btn_x, btn_y, btn_x + 150, btn_y + 80], 
                   outline=btn_color, width=2, fill=(255, 240, 230))
    draw.text((btn_x + 40, btn_y + 25), "Button", fill=btn_color, font=font)
    draw.text((btn_x + 20, btn_y - 20), "PA2", fill=btn_color, font=font)
    
    # 按键连接线
    draw.line([(btn_x + 150, btn_y + 40), (stm32_x - 10, stm32_y + 250)], 
               fill=btn_color, width=2)
    draw.text(((btn_x + 150 + stm32_x - 10)//2 - 30, (btn_y + 40 + stm32_y + 250)//2), 
               "PA2", fill=btn_color, font=font)
    
    # 绘制蜂鸣器（右下）
    buzzer_x, buzzer_y = 950, 500
    draw.rectangle([buzzer_x, buzzer_y, buzzer_x + 150, buzzer_y + 80], 
                   outline=buzzer_color, width=2, fill=(255, 230, 230))
    draw.text((buzzer_x + 30, buzzer_y + 25), "Buzzer", fill=buzzer_color, font=font)
    draw.text((buzzer_x + 10, buzzer_y - 20), "PB15", fill=buzzer_color, font=font)
    
    # 蜂鸣器连接线
    draw.line([(buzzer_x, buzzer_y + 40), (stm32_x + stm32_w + 10, stm32_y + 50)], 
               fill=buzzer_color, width=2)
    draw.text(((buzzer_x + stm32_x + stm32_w + 10)//2 - 30, (buzzer_y + 40 + stm32_y + 50)//2), 
               "PB15", fill=buzzer_color, font=font)
    
    # 绘制图例
    legend_x, legend_y = 500, 700
    draw.text((legend_x, legend_y), "引脚连接说明：", fill=(0, 0, 0), font=font)
    
    legend_items = [
        ("PA0 - LED PWM (TIM2_CH1)", led_color),
        ("PA1 - Light Sensor (ADC1)", sensor_color),
        ("PA2 - Button (GPIO)", btn_color),
        ("PB0/PB1 - Encoder (EXTI)", encoder_color),
        ("PB8/PB9 - OLED (I2C)", oled_color),
        ("PB15 - Buzzer (GPIO)", buzzer_color),
    ]
    
    for i, (text, color) in enumerate(legend_items):
        x = legend_x + (i % 2) * 300
        y = legend_y + 25 + (i // 2) * 20
        draw.rectangle([x, y, x + 10, y + 10], fill=color)
        draw.text((x + 15, y - 3), text, fill=(0, 0, 0), font=font)
    
    # 保存图片
    output_path = r'C:\Users\ASUS\OneDrive\Desktop\智能台灯项目\接线图.png'
    image.save(output_path)
    print(f'接线图已生成：{output_path}')
    return output_path

if __name__ == '__main__':
    create_wiring_diagram()
