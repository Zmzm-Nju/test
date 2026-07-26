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
