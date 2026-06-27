#include "ti_msp_dl_config.h"
#include <math.h>

/* ============================================================
 * 编码电机驱动程序 (TB6612 驱动版)
 * ============================================================
 * 硬件配置 (由 empty.syscfg 生成):
 *   PWM:  TIMA0, PA0=CCP0, 10kHz, 死区 1us
 *   QEI:  TIMG8, PA29=编码器A相, PA30=编码器B相
 *   GPIO: PA2=AIN1(方向), PA1=AIN2(方向), PA3=STBY(使能)
 *
 * TB6612 接线:
 *   PA0  → PWMA     (PWM 信号)
 *   PA2  → AIN1     (方向控制)
 *   PA1  → AIN2     (方向控制, 运行时重新配置为 GPIO)
 *   PA3  → STBY     (使能, 高电平有效)
 * ============================================================ */

/* ---- 常量定义 ---- */
#define PWM_PERIOD               1600U   /* PWM 周期 (10kHz) */
#define PWM_MAX_DUTY             1599U   /* 最大占空比 (99.9%) */

#define ENCODER_PPR              256U    /* 编码器每圈脉冲数 (CPR) */

/* PID 控制参数 */
#define PID_KP                   5.0f    /* 比例系数 */
#define PID_KI                   0.1f    /* 积分系数 */
#define PID_KD                   0.05f   /* 微分系数 */
#define PID_INTEGRAL_MAX         500.0f  /* 积分限幅 */
#define PID_OUTPUT_MAX           ((float)PWM_MAX_DUTY) /* 输出限幅 */

/* 控制周期 */
#define CONTROL_PERIOD_MS        10U     /* 控制周期 10ms */

/* ---- 枚举类型 ---- */
typedef enum {
    MOTOR_DIR_FORWARD  = 0,
    MOTOR_DIR_REVERSE  = 1,
    MOTOR_DIR_STOP     = 2
} MotorDirection;

typedef enum {
    MOTOR_STATE_IDLE    = 0,
    MOTOR_STATE_RUNNING = 1,
    MOTOR_STATE_ERROR   = 2
} MotorState;

/* ---- PID 控制器结构体 ---- */
typedef struct {
    float kp;
    float ki;
    float kd;
    float integral;
    float prevError;
    float integralMax;
    float outputMax;
} PIDController;

/* ---- 全局变量 ---- */
static volatile MotorState     g_motorState = MOTOR_STATE_IDLE;
static volatile MotorDirection g_motorDir   = MOTOR_DIR_STOP;
static volatile int32_t        g_targetSpeed = 0;
static volatile int32_t        g_targetPos   = 0;
static volatile uint16_t       g_pwmDuty     = 0;
static PIDController           g_speedPID;
static PIDController           g_posPID;

/* 编码器位置跟踪 (由 encoderReadPosition 使用) */
static int32_t  g_encLastCount = 0;
static int32_t  g_encPosition  = 0;

/* ============================================================
 * 底层驱动函数
 * ============================================================ */

/* 设置 PWM 占空比 (0 ~ PWM_MAX_DUTY) */
static void pwmSetDuty(uint16_t duty)
{
    uint16_t clampedDuty;

    if (duty > PWM_MAX_DUTY) {
        clampedDuty = PWM_MAX_DUTY;
    } else {
        clampedDuty = duty;
    }

    g_pwmDuty = clampedDuty;
    DL_TimerA_setCaptureCompareValue(PWM_0_INST, clampedDuty,
        DL_TIMER_CC_0_INDEX);
    DL_TimerA_setCaptureCompareValue(PWM_0_INST, clampedDuty,
        DL_TIMER_CC_1_INDEX);
}

/* 设置电机方向 (TB6612: AIN1=PA2, AIN2=PA1) */
static void motorSetDirection(MotorDirection dir)
{
    g_motorDir = dir;

    if (dir == MOTOR_DIR_FORWARD) {
        /* 正转: AIN1=H, AIN2=L */
        DL_GPIO_setPins(MOTOR_DIR_PORT, MOTOR_DIR_DIR_PIN);   /* PA2=H */
        DL_GPIO_clearPins(GPIOA, DL_GPIO_PIN_1);               /* PA1=L */
    } else if (dir == MOTOR_DIR_REVERSE) {
        /* 反转: AIN1=L, AIN2=H */
        DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_DIR_PIN);  /* PA2=L */
        DL_GPIO_setPins(GPIOA, DL_GPIO_PIN_1);                 /* PA1=H */
    } else {
        /* 停止: AIN1=L, AIN2=L (滑行) */
        DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_DIR_PIN);  /* PA2=L */
        DL_GPIO_clearPins(GPIOA, DL_GPIO_PIN_1);               /* PA1=L */
    }
}

/* 使能电机 */
static void motorEnable(void)
{
    DL_GPIO_setPins(MOTOR_EN_PORT, MOTOR_EN_EN_PIN);
    g_motorState = MOTOR_STATE_RUNNING;
}

/* 禁能电机 */
static void motorDisable(void)
{
    DL_GPIO_clearPins(MOTOR_EN_PORT, MOTOR_EN_EN_PIN);
    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_DIR_PIN);  /* AIN1=L */
    DL_GPIO_clearPins(GPIOA, DL_GPIO_PIN_1);                /* AIN2=L */
    pwmSetDuty(0);
    g_motorState = MOTOR_STATE_IDLE;
}

/* 读取编码器原始计数值 */
static uint16_t encoderReadRaw(void)
{
    return (uint16_t)QEI_0_INST->COUNTERREGS.CTR;
}

/* 读取编码器位置 (带符号的 32 位扩展, 防止溢出) */
static int32_t encoderReadPosition(void)
{
    uint16_t rawCount;
    int16_t  delta;

    rawCount = encoderReadRaw();
    delta    = (int16_t)(rawCount - (uint16_t)g_encLastCount);
    g_encPosition += (int32_t)delta;
    g_encLastCount = (int32_t)rawCount;

    return g_encPosition;
}

/* 重置编码器位置 */
static void encoderResetPosition(void)
{
    g_encLastCount = 0;
    g_encPosition  = 0;
}

/* 延迟函数 (简单循环延迟) */
static void delay_ms(uint32_t ms)
{
    volatile uint32_t i;
    for (i = 0; i < (ms * 4000U); i++) {
        __NOP();
    }
}

/* ============================================================
 * 速度计算函数
 * ============================================================
 * RPM = deltaPos * 60000 / (ENCODER_PPR * 4 * CONTROL_PERIOD_MS)
 */

static int32_t encoderReadSpeed(void)
{
    static int32_t prevPos   = 0;
    int32_t        currentPos;
    int32_t        deltaPos;
    int32_t        speedRPM;

    currentPos = encoderReadPosition();
    deltaPos   = currentPos - prevPos;
    prevPos    = currentPos;

    speedRPM = (deltaPos * 60000) /
               ((int32_t)ENCODER_PPR * 4 * (int32_t)CONTROL_PERIOD_MS);

    return speedRPM;
}

/* ============================================================
 * 电机设置函数
 * ============================================================ */

/* 设置电机速度 (-100 ~ 100 表示 -100% ~ 100% 占空比) */
static void motorSetSpeedPercent(int8_t percent)
{
    uint16_t duty;
    MotorDirection dir;

    if (percent == 0) {
        motorDisable();
        return;
    }

    if (percent > 0) {
        dir = MOTOR_DIR_FORWARD;
        if (percent > 100) percent = 100;
    } else {
        dir = MOTOR_DIR_REVERSE;
        if (percent < -100) percent = -100;
    }

    duty = (uint16_t)(((int32_t)percent * (int32_t)PWM_MAX_DUTY) / 100);

    motorSetDirection(dir);
    motorEnable();
    pwmSetDuty(duty);
}

/* ============================================================
 * PID 控制器
 * ============================================================ */

static void pidInit(PIDController *pid, float kp, float ki, float kd,
                    float integralMax, float outputMax)
{
    pid->kp          = kp;
    pid->ki          = ki;
    pid->kd          = kd;
    pid->integral    = 0.0f;
    pid->prevError   = 0.0f;
    pid->integralMax = integralMax;
    pid->outputMax   = outputMax;
}

static float pidCompute(PIDController *pid, float setpoint, float measured)
{
    float error;
    float derivative;
    float output;

    error = setpoint - measured;

    pid->integral += error;
    if (pid->integral > pid->integralMax) {
        pid->integral = pid->integralMax;
    } else if (pid->integral < -pid->integralMax) {
        pid->integral = -pid->integralMax;
    }

    derivative = error - pid->prevError;
    pid->prevError = error;

    output = pid->kp * error + pid->ki * pid->integral + pid->kd * derivative;

    if (output > pid->outputMax) {
        output = pid->outputMax;
    } else if (output < -pid->outputMax) {
        output = -pid->outputMax;
    }

    return output;
}

static void pidReset(PIDController *pid)
{
    pid->integral  = 0.0f;
    pid->prevError = 0.0f;
}

/* ============================================================
 * 速度闭环控制
 * ============================================================ */

static void speedControlLoop(void)
{
    int32_t currentSpeed;
    float   pidOutput;
    int16_t dutyPercent;

    if (g_motorState != MOTOR_STATE_RUNNING) {
        return;
    }

    currentSpeed = encoderReadSpeed();
    pidOutput = pidCompute(&g_speedPID, (float)g_targetSpeed,
                           (float)currentSpeed);
    dutyPercent = (int16_t)pidOutput;

    if (dutyPercent > 100)  dutyPercent = 100;
    if (dutyPercent < -100) dutyPercent = -100;

    motorSetSpeedPercent((int8_t)dutyPercent);
}

/* ============================================================
 * 位置闭环控制
 * ============================================================ */

static void positionControlLoop(void)
{
    int32_t currentPos;
    float   pidOutput;
    int16_t dutyPercent;

    if (g_motorState != MOTOR_STATE_RUNNING) {
        return;
    }

    currentPos = encoderReadPosition();
    pidOutput = pidCompute(&g_posPID, (float)g_targetPos,
                           (float)currentPos);
    dutyPercent = (int16_t)pidOutput;

    if (dutyPercent > 100)  dutyPercent = 100;
    if (dutyPercent < -100) dutyPercent = -100;

    motorSetSpeedPercent((int8_t)dutyPercent);
}

/* ============================================================
 * 电机控制状态机
 * ============================================================ */

typedef enum {
    CONTROL_MODE_OPEN_LOOP  = 0,
    CONTROL_MODE_SPEED      = 1,
    CONTROL_MODE_POSITION   = 2
} ControlMode;

static volatile ControlMode g_controlMode = CONTROL_MODE_OPEN_LOOP;

static void motorControlTask(void)
{
    switch (g_controlMode) {
    case CONTROL_MODE_OPEN_LOOP:
        break;
    case CONTROL_MODE_SPEED:
        speedControlLoop();
        break;
    case CONTROL_MODE_POSITION:
        positionControlLoop();
        break;
    default:
        break;
    }
}

/* ============================================================
 * 主函数
 * ============================================================ */

int main(void)
{
    SYSCFG_DL_init();

    /* 将 PA1 从 PWM 互补输出重新配置为 GPIO, 用于 TB6612 的 AIN2 */
    DL_GPIO_initDigitalOutput(IOMUX_PINCM2);
    DL_GPIO_clearPins(GPIOA, DL_GPIO_PIN_1);
    DL_GPIO_enableOutput(GPIOA, DL_GPIO_PIN_1);

    pidInit(&g_speedPID, PID_KP, PID_KI, PID_KD,
            PID_INTEGRAL_MAX, PID_OUTPUT_MAX);
    pidInit(&g_posPID,  PID_KP, PID_KI, PID_KD,
            PID_INTEGRAL_MAX, PID_OUTPUT_MAX);

    encoderResetPosition();

    /*
     * 演示程序:
     * 阶段1: 开环正转 50%, 2 秒
     * 阶段2: 停止 1 秒
     * 阶段3: 开环反转 30%, 2 秒
     * 阶段4: 停止, 进入速度闭环控制
     * 阶段5: 速度闭环 100 RPM, 持续运行
     */

    /* 阶段1: 开环正转 50% */
    motorSetSpeedPercent(50);
    delay_ms(2000);

    /* 阶段2: 停止 */
    motorSetSpeedPercent(0);
    delay_ms(1000);

    /* 阶段3: 开环反转 30% */
    motorSetSpeedPercent(-30);
    delay_ms(2000);

    /* 阶段4: 停止 */
    motorSetSpeedPercent(0);
    pidReset(&g_speedPID);
    delay_ms(1000);

    /* 阶段5: 速度闭环 */
    g_controlMode = CONTROL_MODE_SPEED;
    g_targetSpeed = 100;
    motorEnable();

    while (1) {
        motorControlTask();
        delay_ms(CONTROL_PERIOD_MS);
    }
}