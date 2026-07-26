#include "ordersystem.h"
#include "message.h"
#include "monitor.h"

// Perform time step advancement
void step() {
    // Implement time step logic here
    if (wb_robot_step(this->timestep) == -1) {
        wb_robot_cleanup();
        exit(EXIT_SUCCESS);
    }
}

void update_sensor_values(){
    step();
    // Update the sensor values here
    this->timer = wb_robot_get_time();
    if(this->timer > 100) this->factory_state[this->id] = 3;
    else if(this->timer > 60) this->factory_state[this->id] = 2;
    else if(this->timer > 30) this->factory_state[this->id] = 1;
}

void init(){
    wb_robot_init();
    memset(this, 0, sizeof(ORDERSYSTEM));
    memcpy(this->name, "orderSystem", sizeof("orderSystem"));
    this->id = 5;

    this->timer = 0.0;
    this->timestep = (int)wb_robot_get_basic_time_step();
    
    this->factory_state[this->id] = 0;

    this->emitter = wb_robot_get_device("emitter");
    this->receiver = wb_robot_get_device("receiver");
    wb_receiver_enable(this->receiver, this->timestep);

    while (true) {
        update_sensor_values();
        while(get_message(this->buffer))
            handle_message(this->buffer);
        update_system_variables();
        if (wb_robot_get_time() > 1.0)
            break;
    }
    this->mode = Idle;
}

void idle(){
    // Implement logic for Idle mode
    // Do nothing
}

