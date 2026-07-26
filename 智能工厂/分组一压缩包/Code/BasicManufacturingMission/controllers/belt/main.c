#include "conveyorbelt.h"
#include "message.h"
#include "monitor.h"

bool task_control();

CONVEYORBELT* this;
int main(int argc, char **argv) {
    this = (CONVEYORBELT*)malloc(sizeof(CONVEYORBELT));
    init();
    while (1) {
        update_sensor_values();
        while(get_message(this->buffer))
            handle_message(this->buffer);
        if(!task_control()) break;
        switch (this->mode)
        {
            case Idle: idle(); break;
            case Running: running(); break;
            case Waiting: waiting(); break;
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
// 传送带的加工循环调度（前进 0.5m、等待机械臂完成、再前进等）由被试者自行组织，
// 此处仅提供最简占位实现：返回 false 使主循环立即退出。
bool task_control(){
    return false;
}
