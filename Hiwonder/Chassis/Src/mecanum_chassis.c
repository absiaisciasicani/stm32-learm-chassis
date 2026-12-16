///*
//  * @file mecanum_chassis.c
//  * @brief 麦克纳姆轮底盘控制模块
//  * @details 添加了电机闭环控制功能，确保四个电机精确同步
//  */

//#include "mecanum_chassis.h"
//#include "motor_module.h"
//#include "math.h"
//#include "tim.h"  // 用于获取系统时间戳
//#include "string.h"
//#define PI 3.1415926f

//// PID控制器参数
//#define KP 0.8f    // 比例系数
//#define KI 0.15f   // 积分系数
//#define KD 0.05f   // 微分系数

//// 电机校准参数结构
//typedef struct {
//    float calibration_factor[4]; // 四个电机的校准系数
//    int32_t last_encoder[4];     // 上一次的编码器值
//    uint32_t last_time;          // 上一次更新时间戳
//} MotorCalibration;

//static MotorCalibration motor_cal; // 电机校准结构实例

///*
//  * @brief 计算快速平方根倒数（优化算法）
//  * @param number 输入值
//  * @return 1/sqrt(number)
//  */
//static float invSqrt(float number) {
//    volatile long i;
//    volatile float x, y;
//    volatile const float f = 1.5F;

//    x = number * 0.5F;
//    y = number;
//    i = *((long*)&y);
//    i = 0x5f375a86 - (i >> 1);
//    y = *((float*)&i);
//    y = y * (f - (x * y * y));
//    return y;
//}

///*
//  * @brief 更新电机校准数据
//  * @param current_time 当前时间戳
//  * @note 在每次运行底盘前调用此函数更新校准数据
//  */
//static void update_motor_calibration(uint32_t current_time) {
//    // 如果是第一次调用，初始化数据
//    static bool first_run = true;
//    if (first_run) {
//        // 默认校准系数为1.0
//        for (int i = 0; i < 4; i++) {
//            motor_cal.calibration_factor[i] = 1.0f;
//        }
//        first_run = false;
//    }
//    
//    // 存储当前时间戳
//    motor_cal.last_time = current_time;
//}

///*
//  * @brief 获取电机实际速度（RPM）
//  * @param actual_speeds 输出数组，包含四个电机的实际速度
//  * @param current_time 当前时间戳
//  * @return 是否成功获取
//  */
//static bool get_motor_actual_speed_rpm(int8_t actual_speeds[4], uint32_t current_time) {
//    // 获取当前编码器值
//    int32_t curr_encoder[4];
//    if (!get_motor_encoder(curr_encoder)) {
//        return false;  // 无法读取编码器值
//    }
//    
//    // 计算时间差（毫秒）
//    uint32_t time_diff = current_time - motor_cal.last_time;
//    if (time_diff == 0) {
//        return false;  // 避免除以零
//    }
//    
//    // 计算每个电机的速度（转/分）
//    for (int i = 0; i < 4; i++) {
//        // 计算编码器变化量（考虑校准系数）
//        float encoder_change = (curr_encoder[i] - motor_cal.last_encoder[i]) * motor_cal.calibration_factor[i];
//        
//        // 编码器每转计数（根据电机型号确定）
//        const float counts_per_rev = 1000.0f; // JGB37-520电机的典型值
//        
//        // 计算转速（RPM）: (Δencoder / counts_per_rev) * (1000ms/s * 60s/min) / time_diff
//        float rpm = (encoder_change / counts_per_rev) * 60000.0f / time_diff;
//        
//        // 将RPM转换为速度百分比(-100% to 100%)
//        const float max_rpm = 110.0f; // JGB37-520电机的最大RPM
//        actual_speeds[i] = (int8_t)((rpm / max_rpm) * 100.0f);
//        
//        // 保存当前编码器值，用于下次计算
//        motor_cal.last_encoder[i] = curr_encoder[i];
//    }
//    
//    return true;
//}

///*
//  * @brief 同步四个电机的速度
//  * @param target_speeds 目标速度数组
//  * @param actual_speeds 实际速度数组
//  * @param current_time 当前时间戳
//  * @note 使用PID控制确保四个电机速度一致
//  */
//static void synchronize_motor_speeds(int8_t target_speeds[4], int8_t actual_speeds[4], uint32_t current_time) {
//    // PID控制器状态（静态变量保持状态）
//    static float integral[4] = {0};          // 积分项
//    static int8_t last_error[4] = {0};        // 上一次误差
//    static uint32_t last_pid_time = 0;       // 上一次PID更新时间
//    
//    // 计算时间差（秒）
//    uint32_t time_diff = current_time - last_pid_time;
//    if (time_diff == 0) {
//        time_diff = 1;  // 避免除以零
//    }
//    float dt = time_diff / 1000.0f;
//    
//    for (int i = 0; i < 4; i++) {
//        // 计算速度误差（目标速度与实际速度差）
//        int8_t error = target_speeds[i] - actual_speeds[i];
//        
//        // 计算PID各项
//        float p_term = KP * error;                // 比例项
//        integral[i] += KI * error * dt;            // 积分项
//        float d_term = KD * (error - last_error[i]) / dt; // 微分项
//        
//        // 积分限幅（防止积分饱和）
//        integral[i] = (integral[i] > 100) ? 100 : (integral[i] < -100) ? -100 : integral[i];
//        
//        // 计算PID输出
//        float pid_output = p_term + integral[i] + d_term;
//        
//        // 应用PID输出调整目标速度
//        target_speeds[i] += (int8_t)pid_output;
//        
//        // 确保目标速度在有效范围内
//        target_speeds[i] = (target_speeds[i] > 100) ? 100 : (target_speeds[i] < -100) ? -100 : target_speeds[i];
//        
//        // 保存当前误差，为下一次计算准备
//        last_error[i] = error;
//    }
//    
//    // 更新时间戳
//    last_pid_time = current_time;
//}

///*
//  * @brief 初始化底盘
//  * @note 设置电机类型并初始化校准结构
//  */
//void mecanum_chassis_init() {
//    // 初始化电机
//    motor_init(MOTOR_TYPE_JGB37_520_12V_110RPM);
//    
//    // 重置校准数据
//    memset(&motor_cal, 0, sizeof(MotorCalibration));
//    for (int i = 0; i < 4; i++) {
//        motor_cal.calibration_factor[i] = 1.0f;
//    }
//}

///*
//  * @brief 运行底盘
//  * @param angle 移动方向角度（0-360度）
//  * @param speed 移动速度（0-255）
//  * @param rot 旋转分量（-100到100）
//  * @param drift 是否启用漂移模式
//  * @details 实现了四个电机的闭环同步控制
//  */
//void mecanum_chassis_run(uint16_t angle, uint8_t speed, int8_t rot, bool drift) {
//    // 获取当前时间戳（用于速度计算）
//    uint32_t current_time = HAL_GetTick();
//    
//    // 更新电机校准数据
//    update_motor_calibration(current_time);
//    
//    // 计算底盘运动学
//    float speed_factor = 1;
//    double rad;
//    
//    // 调整角度参考系（方便计算）
//    angle += 90;
//    rad = angle * PI / 180;
//    
//    // 根据是否旋转调整速度因子
//    speed_factor = (rot == 0) ? 1 : 0.5;
//    
//    // 速度归一化处理
//    speed *= invSqrt(2);
//    
//    // 四电机目标速度数组
//    int8_t target_speeds[4];
//    
//    // 根据模式计算初始目标速度
//    if (drift) {
//        // 漂移模式下的速度计算
//        target_speeds[0] = (speed * sin(rad) - speed * cos(rad)) * speed_factor + rot * speed_factor * 2;
//        target_speeds[1] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor - rot * speed_factor * 2;
//        target_speeds[2] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor;
//        target_speeds[3] = (speed * sin(rad) - speed * cos(rad)) * speed_factor;
//    } else {
//        // 标准模式下的速度计算
//        target_speeds[0] = (speed * sin(rad) - speed * cos(rad)) * speed_factor + rot * speed_factor;
//        target_speeds[1] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor - rot * speed_factor;
//        target_speeds[2] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor + rot * speed_factor;
//        target_speeds[3] = (speed * sin(rad) - speed * cos(rad)) * speed_factor - rot * speed_factor;
//    }
//    
//    // 获取电机实际速度（重要：用于闭环控制）
//    int8_t actual_speeds[4];
//    if (get_motor_actual_speed_rpm(actual_speeds, current_time)) {
//        // 使用PID同步电机速度
//        synchronize_motor_speeds(target_speeds, actual_speeds, current_time);
//    } else {
//        // 如果无法获取实际速度，应用基础校准系数
//        for (int i = 0; i < 4; i++) {
//            target_speeds[i] = (int8_t)(target_speeds[i] * motor_cal.calibration_factor[i]);
//        }
//    }
//    
//    // 设置电机速度
//    set_motor_speed(target_speeds);
//    
//    // 保存校准数据中的编码器值
//    get_motor_encoder(motor_cal.last_encoder);
//}
#include "mecanum_chassis.h"
#include "motor_module.h"
#include "math.h"

#define PI 3.1415926f

static float invSqrt(float number)
{
    volatile long i;
    volatile float x, y;
    volatile const float f = 1.5F;

    x = number * 0.5F;
    y = number;
    i = * (( long * ) &y);
    i = 0x5f375a86 - ( i >> 1 );
    y = * (( float * ) &i);
    y = y * ( f - ( x * y * y ) );
    return y;
}

void mecanum_chassis_init()
{
	motor_init(MOTOR_TYPE_JGB37_520_12V_110RPM);
}

	int8_t motor_speed[4];
void mecanum_chassis_run(uint16_t angle, uint8_t speed, int8_t rot, bool drift)
{

	float speed_factor = 1;
	double rad;

	angle += 90;
	rad = angle * PI / 180;
	speed_factor = (rot == 0) ? 1 : 0.5;
	
	speed *= invSqrt(2);
	
	if (drift)
	{
//		motor_speed[0] = (speed * sin(rad) - speed * cos(rad)) * speed_factor;
//		motor_speed[2] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor;
//		motor_speed[3] = (speed * sin(rad) - speed * cos(rad)) * speed_factor - rot * speed_factor * 2;
//		motor_speed[1] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor + rot * speed_factor * 2;
		
		motor_speed[0] = (speed * sin(rad) - speed * cos(rad)) * speed_factor + rot * speed_factor * 2;		/* 俯视 右前轮 - M1口*/
		motor_speed[1] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor - rot * speed_factor * 2;	/* 俯视 右后轮 - M2口*/
		motor_speed[2] = -(speed * sin(rad) + speed * cos(rad)) * speed_factor;								/* 俯视 左前轮 - M3口*/
		motor_speed[3] = (speed * sin(rad) - speed * cos(rad)) * speed_factor;								/* 俯视 左后轮 - M4口*/
	}
	else
	{
		
		motor_speed[0] = (speed * sin(rad) - speed * cos(rad)) * 1.048*speed_factor + rot * speed_factor;			/* 俯视 右前轮 - M1口*/
		motor_speed[1] = -(speed * sin(rad) + speed * cos(rad)) * 1*speed_factor - rot * speed_factor;		/* 俯视 右后轮 - M2口*/
		motor_speed[2] = -(speed * sin(rad) + speed * cos(rad)) * 1*speed_factor + rot * speed_factor;		/* 俯视 左前轮 - M3口*/
		motor_speed[3] = (speed * sin(rad) - speed * cos(rad)) * 1*speed_factor - rot * speed_factor;			
	}
	set_motor_speed(motor_speed);
	}