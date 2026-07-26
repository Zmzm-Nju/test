#include "ordersystem.h"
#include "message.h"
#include "monitor.h"

bool task_control();

ORDERSYSTEM* this;
int main(int argc, char **argv) {
    this = (ORDERSYSTEM*)malloc(sizeof(ORDERSYSTEM));
    init();
    while (1) {
        update_sensor_values();
        while(get_message(this->buffer))
            handle_message(this->buffer);
        if(!task_control()) break;
        switch (this->mode)
        {
            case Idle: idle(); break;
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
// 订单系统只需在 update_sensor_values() 中周期性维护 factory_state，
// 无需切换控制模式；此处直接返回 false 使主循环立即退出。
bool task_control(){
    return false;
}
