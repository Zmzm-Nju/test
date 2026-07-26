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

