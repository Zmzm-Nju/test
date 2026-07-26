#include "collectarm.h"
#include "message.h"
#include "monitor.h"

bool task_control();

COLLECTARM* this;
int main(int argc, char **argv) {
    this = (COLLECTARM*)malloc(sizeof(COLLECTARM));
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
// 本示例实现 CollectCan：完整的一次收集动作 (Idle → Grasping → AdjustingAngle
// → Releasing → AdjustingAngle → Idle) 并循环执行，累计 local_collected_cans
// 达到 5 后返回 false 退出主循环。
bool task_control(){
    if(this->local_collected_cans >= 5) return false;

    switch(this->mode){
        case Idle:{
            if(this->object_distance < 500){
                this->counter = 40;
                this->gripper_close_position = 0.90;
                this->mode = Grasping;
            }
        } break;
        case Grasping:{
            if(this->counter <= 0){
                this->target_joint[0] = this->collecting_joint[0];
                this->target_joint[1] = this->collecting_joint[1];
                this->target_joint[2] = this->collecting_joint[2];
                this->target_joint[3] = this->collecting_joint[3];
                this->target_wrist_position = this->collecting_wrist_position;
                this->mode = AdjustingAngle;
            }
        } break;
        case AdjustingAngle:{
            if(this->wrist_error < 0.05){
                // 到位后区分两种阶段：先前是抓取后调整（进入 Releasing），
                // 还是释放后调整（返回 Idle 并累计计数）。
                if(this->target_wrist_position == this->collecting_wrist_position){
                    this->counter = 40;
                    this->gripper_open_position = 0.0;
                    this->mode = Releasing;
                } else {
                    this->local_collected_cans++;
                    printf("c_arm: collected %d can(s)\n", this->local_collected_cans);
                    this->mode = Idle;
                }
            }
        } break;
        case Releasing:{
            if(this->counter <= 0){
                this->target_joint[0] = this->parallel_joint[0];
                this->target_joint[1] = this->parallel_joint[1];
                this->target_joint[2] = this->parallel_joint[2];
                this->target_joint[3] = this->parallel_joint[3];
                this->target_wrist_position = this->parallel_wrist_position;
                this->mode = AdjustingAngle;
            }
        } break;
        default: break;
    }
    return true;
}
