/*
 * Copyright (c) 2020, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"

/* ADC转换完成标志，在中断服务函数中置位 */
volatile bool gCheckADC;
/* ADC转换结果存储变量 */
volatile uint16_t gAdcResult;

int main(void)
{
    /* 系统外设初始化（时钟、GPIO、ADC等） */
    SYSCFG_DL_init();

    /* 使能ADC12外设中断 */
    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
    /* 初始化转换完成标志为false */
    gCheckADC = false;

    while (1) {
        /* 启动ADC12单次转换 */
        DL_ADC12_startConversion(ADC12_0_INST);

        /* 等待ADC转换完成（由中断服务函数置位gCheckADC） */
        while (false == gCheckADC) 
        {
            
        }

        /* 读取ADC12存储器0中的转换结果 */
        gAdcResult = DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_0);

        /* 根据转换结果控制LED亮灭 */
        if (gAdcResult > 0x7ff) 
        {
            /* 转换结果大于参考电压一半时，熄灭LED */
            DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_1_PIN);
        }
        else 
        {
            /* 转换结果小于等于参考电压一半时，点亮LED */
            DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_1_PIN);
        }
        /* 重置转换完成标志，为下一次转换做准备 */
        gCheckADC = false;
        /* 重新使能ADC转换 */
        DL_ADC12_enableConversions(ADC12_0_INST);
    }
}

/* ADC12中断服务函数 */
void ADC12_0_INST_IRQHandler(void)
{
    /* 获取并判断当前挂起的中断类型 */
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
        case DL_ADC12_IIDX_MEM0_RESULT_LOADED:
            /* 存储器0转换结果加载完成，置位标志 */
            gCheckADC = true;
            break;
        default:
            break;
    }
}