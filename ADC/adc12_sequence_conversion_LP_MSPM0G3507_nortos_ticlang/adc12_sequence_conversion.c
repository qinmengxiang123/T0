/*
 * Copyright (c) 2023, Texas Instruments Incorporated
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

/* ADC序列转换完成标志，由中断服务函数置位 */
volatile bool gCheckADC;

/* 结果缓冲区大小，可存储64轮转换结果 */
#define RESULT_SIZE (64)
/* ADC通道0~3的转换结果缓冲区，各存储64个采样值 */
volatile uint16_t gAdcResult0[RESULT_SIZE];
volatile uint16_t gAdcResult1[RESULT_SIZE];
volatile uint16_t gAdcResult2[RESULT_SIZE];
volatile uint16_t gAdcResult3[RESULT_SIZE];

int main(void)
{
    /* 系统外设初始化（时钟、GPIO、ADC等） */
    SYSCFG_DL_init();
    /* 使能ADC12外设中断 */
    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);

    /* 初始化转换完成标志和缓冲区索引 */
    gCheckADC  = false;
    uint16_t i = 0;

    while (1) {
        /* 启动ADC12序列转换（依次转换4个通道） */
        DL_ADC12_startConversion(ADC12_0_INST);

        /* 等待所有通道转换完成，使用WFE进入低功耗等待 */
        while (gCheckADC == false) {
            __WFE();
        }

        /* 读取各通道的转换结果并存入对应缓冲区 */
        gAdcResult0[i] =
            DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_0);
        gAdcResult1[i] =
            DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_1);
        gAdcResult2[i] =
            DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_2);
        gAdcResult3[i] =
            DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_3);

        /* 索引递增，准备下一轮存储 */
        i++;
        /* 重置转换完成标志 */
        gCheckADC = false;
        /* 缓冲区满时触发断点，便于调试查看数据，然后重置索引 */
        if (i >= RESULT_SIZE) {
            __BKPT(0);
            i = 0;
        } else {
            ; /* 缓冲区未满，无需操作 */
        }
        /* 重新使能ADC转换，准备下一轮序列转换 */
        DL_ADC12_enableConversions(ADC12_0_INST);
    }
}

/* ADC12中断服务函数：检测最后一个通道（MEM3）转换完成，置位标志 */
void ADC12_0_INST_IRQHandler(void)
{
    /* 获取并判断当前挂起的中断类型 */
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
        case DL_ADC12_IIDX_MEM3_RESULT_LOADED:
            /* 存储器3（最后一个通道）转换结果加载完成，置位标志 */
            gCheckADC = true;
            break;
        default:
            break;
    }
}