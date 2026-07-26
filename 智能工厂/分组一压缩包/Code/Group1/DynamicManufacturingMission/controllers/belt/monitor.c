#include "monitor.h"

void waiting()
{
    // Waiting 模式下传送带保持静止。
    wb_motor_set_velocity(this->belt_motor, 0.0);
    this->current_speed = 0.0;
    // 等待所有机械臂恢复正常。
    if (!this->arm_fault[1] && !this->arm_fault[2] && !this->arm_fault[3] && !this->arm_fault[4]) {
        printf("Conveyor: all arms recovered, returning to last Mode.\n");
        this->mode = this->previous_mode;
        this->in_fault_tolerance = false;
    }
}

bool check_conveyor_wait()
{
    /*
     * 任意机械臂异常时，传送带进入 Waiting。
     * arm_fault 是系统变量副本，由系统变量同步机制传播。
     */
    if (this->arm_fault[1] || this->arm_fault[2] || this->arm_fault[3] || this->arm_fault[4]) {
        printf(
            "Conveyor: arm fault detected, waiting. fault = [%d, %d, %d, %d]\n",
            this->arm_fault[1],
            this->arm_fault[2],
            this->arm_fault[3],
            this->arm_fault[4]
        );
        this->previous_mode = this->mode;
        return true;
    }
    return false;
}

