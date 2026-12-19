# -*- coding: utf-8 -*-
"""0x11 读全部 PWM 量程：4 字节 -> MAX_PID_CHANNEL 字节"""
import os

P = os.path.join('APP V6', r'HARDWARE\src\APP.c')
t = open(P, 'rb').read().decode('gb18030').replace('\r\n', '\n')

old = '''				if (ch == 0xFF) // 读取所有3个通道
				{
						uint8_t pwm_data[4] = {0};
						__disable_irq();
						for (uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
						{
								pwm_data[i] = (PWM_MAX_SCALE[i] > PWM_MAX_SCALE_HARD_LIMIT) ? 
															PWM_MAX_SCALE_HARD_LIMIT : (uint8_t)PWM_MAX_SCALE[i];
						}
						__enable_irq();
						Return_DataFrame(&huart3, pwm_data, 4);
				}'''
assert t.count(old) == 1, f'匹配 {t.count(old)} 次'

new = '''				if (ch == 0xFF) // 新增逻辑：读取所有通道（返回 MAX_PID_CHANNEL 字节，不再是固定 4 字节）
				{
						uint8_t pwm_data[MAX_PID_CHANNEL] = {0};
						__disable_irq();
						for (uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
						{
								pwm_data[i] = (PWM_MAX_SCALE[i] > PWM_MAX_SCALE_HARD_LIMIT) ? 
															PWM_MAX_SCALE_HARD_LIMIT : (uint8_t)PWM_MAX_SCALE[i];
						}
						__enable_irq();
						Return_DataFrame(&huart3, pwm_data, MAX_PID_CHANNEL);
				}'''
t = t.replace(old, new, 1)

open(P, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))

# 校验
raw = open(P, 'rb').read()
raw.decode('gb18030')
body = raw.decode('gb18030').replace('\r\n', '\n')
assert body.count('{') == body.count('}')
assert 'pwm_data[4]' not in body
print('0x11 FIX OK, braces balanced')
