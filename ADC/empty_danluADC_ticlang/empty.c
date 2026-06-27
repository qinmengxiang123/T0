/*
 * Copyright (c) 2021, Texas Instruments Incorporated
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

#include "ti_msp_dl_config.h" // 包含由SysConfig工具生成的MSPM0驱动库配置头文件

volatile bool ADC_Flag;
volatile uint16_t ADC_Val;

int main(void) // 主函数入口
{
    SYSCFG_DL_init(); // 调用SysConfig生成的初始化函数，完成电源、GPIO、系统时钟、ADC等模块的初始化

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN); // 使能ADC12_0的中断，允许ADC转换完成后触发中断服务函数

    while (1) // 主循环，程序在此无限循环运行
    {
        ADC_Flag = false;
        DL_ADC12_startConversion(ADC12_0_INST);

        while(ADC_Flag == false);

        ADC_Val = DL_ADC12_getMemResult(ADC12_0_INST,DL_ADC12_MEM_IDX_0);
    }
}


void ADC12_0_INST_IRQHandler(void) // ADC12_0中断服务函数，当ADC转换完成时由硬件自动调用
{
    // switch(1)
    // {

    // }
}