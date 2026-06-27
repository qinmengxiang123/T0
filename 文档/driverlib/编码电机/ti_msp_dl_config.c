/*
 * ti_msp_dl_config.c - 编码电机控制系统初始化
 */

#include "ti_msp_dl_config.h"

DL_TimerG_backupConfig gQEI_0Backup;
DL_TimerA_backupConfig gPWM_0Backup;

SYSCONFIG_WEAK void SYSCFG_DL_init(void)
{
    SYSCFG_DL_initPower();
    SYSCFG_DL_GPIO_init();
    
    SYSCFG_DL_SYSCTL_init();
    SYSCFG_DL_QEI_0_init();
    SYSCFG_DL_PWM_0_init();

    gQEI_0Backup.backupRdy = false;
    gPWM_0Backup.backupRdy = false;
}

SYSCONFIG_WEAK bool SYSCFG_DL_saveConfiguration(void)
{
    bool retStatus = true;

    retStatus &= DL_TimerG_saveConfiguration(QEI_0_INST, &gQEI_0Backup);
    retStatus &= DL_TimerA_saveConfiguration(PWM_0_INST, &gPWM_0Backup);

    return retStatus;
}

SYSCONFIG_WEAK bool SYSCFG_DL_restoreConfiguration(void)
{
    bool retStatus = true;

    retStatus &= DL_TimerG_restoreConfiguration(QEI_0_INST, &gQEI_0Backup, false);
    retStatus &= DL_TimerA_restoreConfiguration(PWM_0_INST, &gPWM_0Backup, false);

    return retStatus;
}

SYSCONFIG_WEAK void SYSCFG_DL_initPower(void)
{
    DL_GPIO_reset(GPIOA);
    DL_GPIO_reset(GPIOB);
    DL_TimerG_reset(QEI_0_INST);
    DL_TimerA_reset(PWM_0_INST);

    DL_GPIO_enablePower(GPIOA);
    DL_GPIO_enablePower(GPIOB);
    DL_TimerG_enablePower(QEI_0_INST);
    DL_TimerA_enablePower(PWM_0_INST);
    
    delay_cycles(POWER_STARTUP_DELAY);
}

SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
{
    /* QEI编码器输入引脚 */
    DL_GPIO_initPeripheralInputFunction(GPIO_QEI_0_PHA_IOMUX, GPIO_QEI_0_PHA_IOMUX_FUNC);
    DL_GPIO_initPeripheralInputFunction(GPIO_QEI_0_PHB_IOMUX, GPIO_QEI_0_PHB_IOMUX_FUNC);

    /* PWM输出引脚 (带互补输出) */
    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_0_C0_IOMUX, GPIO_PWM_0_C0_IOMUX_FUNC);
    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_0_C0_CMPL_IOMUX, GPIO_PWM_0_C0_CMPL_IOMUX_FUNC);
    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_0_C1_IOMUX, GPIO_PWM_0_C1_IOMUX_FUNC);
    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_0_C1_CMPL_IOMUX, GPIO_PWM_0_C1_CMPL_IOMUX_FUNC);

    /* LED指示灯 */
    DL_GPIO_initDigitalOutput(GPIO_LEDS_USER_LED_1_IOMUX);
    DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_1_PIN);
    DL_GPIO_enableOutput(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_1_PIN);

    /* 按键输入 (带内部上拉) */
    DL_GPIO_initDigitalInputFeatures(GPIO_BUTTONS_USER_BUTTON_1_PIN,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
        DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_clearInterruptStatus(GPIO_BUTTONS_PORT, GPIO_BUTTONS_USER_BUTTON_1_PIN);
    DL_GPIO_enableInterrupt(GPIO_BUTTONS_PORT, GPIO_BUTTONS_USER_BUTTON_1_PIN,
        DL_GPIO_INTERRUPT_FALLING_EDGE);
}

SYSCONFIG_WEAK void SYSCFG_DL_SYSCTL_init(void)
{
    DL_SYSCTL_setBORThreshold(DL_SYSCTL_BOR_THRESHOLD_LEVEL_0);
    DL_SYSCTL_setSYSOSCFreq(DL_SYSCTL_SYSOSC_FREQ_BASE);
    DL_SYSCTL_disableHFXT();
    DL_SYSCTL_disableSYSPLL();
}

/* QEI编码器初始化 */
static const DL_TimerG_ClockConfig gQEI_0ClockConfig = {
    .clockSel = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
    .prescale = 0U
};

SYSCONFIG_WEAK void SYSCFG_DL_QEI_0_init(void)
{
    DL_TimerG_setClockConfig(QEI_0_INST, (DL_TimerG_ClockConfig *) &gQEI_0ClockConfig);

    /* 配置为2输入模式QEI */
    DL_TimerG_configQEI(QEI_0_INST, DL_TIMER_QEI_MODE_2_INPUT,
        DL_TIMER_CC_INPUT_INV_NOINVERT, DL_TIMER_CC_0_INDEX);
    DL_TimerG_configQEI(QEI_0_INST, DL_TIMER_QEI_MODE_2_INPUT,
        DL_TIMER_CC_INPUT_INV_NOINVERT, DL_TIMER_CC_1_INDEX);
    
    /* 设置最大计数值 */
    DL_TimerG_setLoadValue(QEI_0_INST, 65535);
    
    /* 使能方向改变中断 */
    DL_TimerG_enableInterrupt(QEI_0_INST, DL_TIMER_EVENT_DC_EVENT);

    DL_TimerG_enableClock(QEI_0_INST);
}

/* PWM电机驱动初始化 (带死区) */
static const DL_TimerA_ClockConfig gPWM_0ClockConfig = {
    .clockSel = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_256,
    .prescale = 0U
};

SYSCONFIG_WEAK void SYSCFG_DL_PWM_0_init(void)
{
    DL_TimerA_setClockConfig(PWM_0_INST, (DL_TimerA_ClockConfig *) &gPWM_0ClockConfig);

    /* 配置为中心对齐PWM模式，带死区 */
    DL_TimerA_configPWMMode(PWM_0_INST, 
        DL_TIMER_PWM_MODE_CENTER_ALIGNED_CONTINUOUS,
        DL_TIMER_PWM_OUTPUT_PATTERN_ACTIVE_LOW_COMPL_HIGH,
        DL_TIMER_CC_RELOAD_LOAD_ON_MATCH_OR_INDEX,
        DL_TIMER_COUNT_DIRECTION_UP, 100000);  /* 周期: 100000 */

    /* 设置死区时间 (防止H桥直通) */
    DL_TimerA_setDeadTime(PWM_0_INST, 200, DL_TIMER_DEADTIME_INSERT_ON_BOTH_EDGES);

    /* 初始占空比设置 - 默认正转50% */
    DL_TimerA_setCompareValue(PWM_0_INST, DL_TIMER_CC_0_INDEX, 50000);
    DL_TimerA_setCompareValue(PWM_0_INST, DL_TIMER_CC_1_INDEX, 0);

    DL_TimerA_enableClock(PWM_0_INST);
}