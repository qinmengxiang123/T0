/*
 * ti_msp_dl_config.h - 编码电机控制系统配置
 * MSPM0G3507 配置文件
 */

#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_LP_MSPM0G3507
#define CONFIG_MSPM0G3507

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)

#define CPUCLK_FREQ                                                     32000000

/* QEI编码器配置 - 使用TIMG8 */
#define QEI_0_INST                                                         TIMG8
#define QEI_0_INST_IRQHandler                                   TIMG8_IRQHandler
#define QEI_0_INST_INT_IRQN                                     (TIMG8_INT_IRQn)

#define GPIO_QEI_0_PHA_PORT                                                GPIOA
#define GPIO_QEI_0_PHA_PIN                                        DL_GPIO_PIN_29
#define GPIO_QEI_0_PHA_IOMUX                                      (IOMUX_PINCM4)
#define GPIO_QEI_0_PHA_IOMUX_FUNC                     IOMUX_PINCM4_PF_TIMG8_CCP0

#define GPIO_QEI_0_PHB_PORT                                                GPIOA
#define GPIO_QEI_0_PHB_PIN                                        DL_GPIO_PIN_30
#define GPIO_QEI_0_PHB_IOMUX                                      (IOMUX_PINCM5)
#define GPIO_QEI_0_PHB_IOMUX_FUNC                     IOMUX_PINCM5_PF_TIMG8_CCP1

/* PWM电机驱动配置 - 使用TIMA0 (带死区) */
#define PWM_0_INST                                                         TIMA0
#define PWM_0_INST_IRQHandler                                   TIMA0_IRQHandler
#define PWM_0_INST_INT_IRQN                                     (TIMA0_INT_IRQn)
#define PWM_0_INST_CLK_FREQ                                               125000

/* PWM通道0 - 电机正转 */
#define GPIO_PWM_0_C0_PORT                                                 GPIOA
#define GPIO_PWM_0_C0_PIN                                          DL_GPIO_PIN_8
#define GPIO_PWM_0_C0_IOMUX                                      (IOMUX_PINCM19)
#define GPIO_PWM_0_C0_IOMUX_FUNC                     IOMUX_PINCM19_PF_TIMA0_CCP0
#define GPIO_PWM_0_C0_IDX                                    DL_TIMER_CC_0_INDEX

#define GPIO_PWM_0_C0_CMPL_PORT                                            GPIOA
#define GPIO_PWM_0_C0_CMPL_PIN                                    DL_GPIO_PIN_22
#define GPIO_PWM_0_C0_CMPL_IOMUX                                 (IOMUX_PINCM47)
#define GPIO_PWM_0_C0_CMPL_IOMUX_FUNC           IOMUX_PINCM47_PF_TIMA0_CCP0_CMPL

/* PWM通道1 - 电机反转 */
#define GPIO_PWM_0_C1_PORT                                                 GPIOB
#define GPIO_PWM_0_C1_PIN                                          DL_GPIO_PIN_9
#define GPIO_PWM_0_C1_IOMUX                                      (IOMUX_PINCM26)
#define GPIO_PWM_0_C1_IOMUX_FUNC                     IOMUX_PINCM26_PF_TIMA0_CCP1
#define GPIO_PWM_0_C1_IDX                                    DL_TIMER_CC_1_INDEX

#define GPIO_PWM_0_C1_CMPL_PORT                                            GPIOA
#define GPIO_PWM_0_C1_CMPL_PIN                                    DL_GPIO_PIN_25
#define GPIO_PWM_0_C1_CMPL_IOMUX                                 (IOMUX_PINCM55)
#define GPIO_PWM_0_C1_CMPL_IOMUX_FUNC           IOMUX_PINCM55_PF_TIMA0_CCP1_CMPL

/* LED指示灯 */
#define GPIO_LEDS_PORT                                                   (GPIOA)
#define GPIO_LEDS_USER_LED_1_PIN                                 (DL_GPIO_PIN_0)
#define GPIO_LEDS_USER_LED_1_IOMUX                                (IOMUX_PINCM1)

/* 按键输入 */
#define GPIO_BUTTONS_PORT                                               (GPIOA)
#define GPIO_BUTTONS_USER_BUTTON_1_PIN                          (DL_GPIO_PIN_1)
#define GPIO_BUTTONS_USER_BUTTON_1_IOMUX                       (IOMUX_PINCM2)
#define GPIO_BUTTONS_USER_BUTTON_1_IIDX              (DL_GPIO_INTERRUPT_PIN_1_IIDX)
#define GPIO_BUTTONS_INT_IRQN                                  (GPIOA_INT_IRQN)

/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);
void SYSCFG_DL_QEI_0_init(void);
void SYSCFG_DL_PWM_0_init(void);

bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */