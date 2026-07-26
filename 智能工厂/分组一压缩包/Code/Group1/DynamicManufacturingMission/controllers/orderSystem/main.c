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
