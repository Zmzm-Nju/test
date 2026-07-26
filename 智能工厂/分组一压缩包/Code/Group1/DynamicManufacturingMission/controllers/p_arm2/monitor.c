#include "monitor.h"

void restarting()
{
    /*
     * 第一次进入 Restarting 时记录起始时间。
     */
    static int restart_initialized = 0;
    if (!restart_initialized) {
        this->restarting_start_time = this->timer;
        restart_initialized = 1;
        printf("Arm%d: restarting started.\n", this->id);

        /*
         * 重启期间停止机械臂运动。
         * 保持当前关节位置，避免突变。
         */
        for (int i = 0; i < 4; ++i) {
            wb_motor_set_position(this->ur_motors[i], INFINITY);
            wb_motor_set_velocity(this->ur_motors[i], 0.0);
        }
        for (int i = 0; i < 3; ++i) {
            wb_motor_set_velocity(this->hand_motors[i], 0.0);
        }
    }

    /*
     * 等待 3s，模拟重启过程。
     */
    if (this->timer - this->restarting_start_time >= 3.0) {
        this->arm_fault[this->id] = 0;
        restart_initialized = 0;
        for (int i = 0; i < 4; ++i) {
            wb_motor_set_velocity(this->ur_motors[i], this->speed);
        }
        for (int i = 0; i < 3; ++i) {
            wb_motor_set_velocity(this->hand_motors[i], this->speed);
        }
        switch (this->previous_mode) {
            case AdjustingAngle:
                for (int i = 0; i < 4; ++i) {
                    wb_motor_set_position(this->ur_motors[i], this->target_joint[i]);
                }
                break;

            case Grasping:
                for (int i = 0; i < 3; ++i) {
                    wb_motor_set_position(
                        this->hand_motors[i],
                        this->gripper_close_position
                    );
                }
                break;

            case Releasing:
                for (int i = 0; i < 3; ++i) {
                    wb_motor_set_position(
                        this->hand_motors[i],
                        wb_motor_get_min_position(this->hand_motors[i])
                    );
                }
                break;


            case Processing:
                for (int i = 0; i < 4; ++i) {
                    wb_motor_set_position(this->ur_motors[i], this->target_joint[i]);
                }
                for (int i = 0; i < 3; ++i) {
                    wb_motor_set_position(
                        this->hand_motors[i],
                        this->gripper_close_position
                    );
                }
                break;

            case Idle:
                for (int i = 0; i < 4; ++i) {
                    wb_motor_set_position(this->ur_motors[i], this->target_joint[i]);
                }
                break;

            default:
                break;
        }
        this->in_fault_tolerance = false;
        this->mode = this->previous_mode;
        printf("Arm%d: restarting finished, switching to previous Mode.\n", this->id);
    }
}

bool check_arm_low_battery()
{
    return false;
}

bool check_arm_state()
{
    /*
     * 低概率随机模拟机械臂异常。
     * rand() % 10000 < 5 表示约 0.05% 的单周期异常概率。
     * 概率不能太高，否则机械臂会频繁重启，主任务难以推进。
     */
    static int error_once = 0;
    if(!error_once){
        int abnormal = (rand() % 10000) < 5;
        if (abnormal) {
            error_once = 1;
            printf("Arm%d: abnormal state detected, switching to Restarting.\n", this->id);
            this->arm_fault[this->id] = 1;
            this->previous_mode = this->mode;
            return true;
        }
    }
    return false;
}

void reportLowBattery()
{
    printf(
        "Arm%d: low battery before Processing, battery_level = %.2f%%\n",
        this->id,
        this->battery_level
    );
}

