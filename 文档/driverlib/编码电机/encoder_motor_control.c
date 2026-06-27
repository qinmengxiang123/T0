/*
 * 编码电机控制程序 - MSPM0G3507
 * 功能：使用QEI读取编码器位置 + PWM驱动电机 + 按键控制正反转
 * 
 * 硬件连接：
 * - 编码器A相: PA29 (TIMG8_CCP0)
 * - 编码器B相: PA30 (TIMG8_CCP1)
 * - PWM输出0: PA8 (TIMA0_CCP0) - 电机正转
 * - PWM输出1: PB9 (TIMA0_CCP1) - 电机反转
 * - 方向指示LED: PA0
 * - 控制按键: PA1 (低电平有效)
 */

#include "ti_msp_dl_config.h"

volatile uint32_t encoderPosition = 0;
volatile int8_t motorDirection = 1;  // 1: 正转, -1: 反转
volatile bool buttonPressed = false;

int main(void)
{
    SYSCFG_DL_init();

    NVIC_EnableIRQ(QEI_0_INST_INT_IRQN);
    NVIC_EnableIRQ(GPIO_BUTTONS_INT_IRQN);

    DL_TimerG_startCounter(QEI_0_INST);
    DL_TimerA_startCounter(PWM_0_INST);

    while (1) {
        if (buttonPressed) {
            motorDirection = -motorDirection;
            
            DL_TimerA_stopCounter(PWM_0_INST);
            
            if (motorDirection == 1) {
                DL_TimerA_setCompareValue(PWM_0_INST, DL_TIMER_CC_0_INDEX, 50000);
                DL_TimerA_setCompareValue(PWM_0_INST, DL_TIMER_CC_1_INDEX, 0);
                DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_1_PIN);
            } else {
                DL_TimerA_setCompareValue(PWM_0_INST, DL_TIMER_CC_0_INDEX, 0);
                DL_TimerA_setCompareValue(PWM_0_INST, DL_TIMER_CC_1_INDEX, 50000);
                DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_1_PIN);
            }
            
            DL_TimerA_startCounter(PWM_0_INST);
            buttonPressed = false;
            
            delay_cycles(CPUCLK_FREQ / 100); 
        }

        __WFI();
    }
}

void QEI_0_INST_IRQHandler(void)
{
    switch (DL_TimerG_getPendingInterrupt(QEI_0_INST)) {
        case DL_TIMER_IIDX_DC_EVENT:
            if (DL_TimerG_getQEIDirection(QEI_0_INST) == DL_TIMER_QEI_DIR_DOWN) {
                encoderPosition--;
            } else {
                encoderPosition++;
            }
            break;
        default:
            break;
    }
}

void GPIO_BUTTONS_IRQHandler(void)
{
    switch (DL_GPIO_getPendingInterrupt(GPIO_BUTTONS_PORT)) {
        case GPIO_BUTTONS_USER_BUTTON_1_IIDX:
            buttonPressed = true;
            break;
        default:
            break;
    }
}