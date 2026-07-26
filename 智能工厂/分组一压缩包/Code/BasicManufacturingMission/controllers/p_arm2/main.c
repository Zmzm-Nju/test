#include "processarm.h"
#include "message.h"
#include "monitor.h"

bool task_control();

PROCESSARM* this;
int main(int argc, char **argv) {
    this = (PROCESSARM*)malloc(sizeof(PROCESSARM));
    init();
    while (1) {
        update_sensor_values();
        while(get_message(this->buffer))
            handle_message(this->buffer);
        if(!task_control()) break;
        switch (this->mode)
        {
            case Idle: idle(); break;
            case Grasping: grasping(); break;
            case Releasing: releasing(); break;
            case AdjustingAngle: adjustingangle(); break;
            case Processing: processing(); break;
            case Restarting: restarting(); break;
            default: break;
        }
        // send message and store state for next cycle here
        update_system_variables();
    };
    // clean up resources
    return 0;
}

// 示例代码仅用于展示接口用法（参数设置、模式切换、完成条件判断、退出方式），
// 请勿受限于其结构；实际任务逻辑（含多组件协同、循环退出、监控容错时机）可完全自定义。
//
// 本示例仅实现 ProcessArmInit：将加工机械臂调整到与传送带平行的位置。
// 一次调整完成后即返回 false 退出主循环，不涉及后续 Grasping / Processing /
// Releasing 与多组件协同。
bool task_control(){
    static int stage = 0;
    switch(stage){
        case 0:{
            this->target_joint[0] = this->parallel_joint[0];
            this->target_joint[1] = this->parallel_joint[1];
            this->target_joint[2] = this->parallel_joint[2];
            this->target_joint[3] = this->parallel_joint[3];
            this->target_wrist_position = this->parallel_wrist_position;
            this->mode = AdjustingAngle;
            stage++;
            printf("Arm%d: init - adjusting to parallel position\n", this->id);
        } break;
        case 1:{
            if(this->wrist_error < 0.05){
                this->mode = Idle;
                stage++;
                printf("Arm%d: init - reached parallel position\n", this->id);
            }
        } break;
        case 2:{
            return false;
        } break;
    }
    return true;
}
