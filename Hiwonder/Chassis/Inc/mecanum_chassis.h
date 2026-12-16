//#ifndef __MECANUM_CHASSIS_H_
//#define __MECANUM_CHASSIS_H_

//#include "stdint.h"
//#include "stdbool.h"

//void mecanum_chassis_init(void);
//void mecanum_chassis_run(uint16_t angle, uint8_t speed, int8_t rot, bool drift);
//static void update_motor_calibration(uint32_t current_time);
//static bool get_motor_actual_speed_rpm(int8_t actual_speeds[4], uint32_t current_time);
//static void synchronize_motor_speeds(int8_t target_speeds[4], int8_t actual_speeds[4], uint32_t current_time);
//#endif
#ifndef __MECANUM_CHASSIS_H_
#define __MECANUM_CHASSIS_H_

#include "stdint.h"
#include "stdbool.h"

void mecanum_chassis_init(void);
void mecanum_chassis_run(uint16_t angle, uint8_t speed, int8_t rot, bool drift);

#endif
