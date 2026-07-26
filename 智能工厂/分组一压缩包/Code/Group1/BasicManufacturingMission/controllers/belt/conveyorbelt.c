#include "conveyorbelt.h"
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
    if (this->mode == Running) {
        this->moved_distance += (this->timestep / 1000.0) * fabs(this->current_speed);
    }
}

void init(){
    wb_robot_init();
    memset(this, 0, sizeof(CONVEYORBELT));
    memcpy(this->name, "belt", sizeof("belt"));
    this->id = 0;

    this->timer = 0.0;
    this->timestep = (int)wb_robot_get_basic_time_step();

    this->belt_motor = wb_robot_get_device("belt_motor");
    wb_motor_set_position(this->belt_motor, INFINITY);
    wb_motor_set_velocity(this->belt_motor, 0.0);
    this->emitter = wb_robot_get_device("emitter");
    this->receiver = wb_robot_get_device("receiver");
    wb_receiver_enable(this->receiver, this->timestep);

    this->target_speed = 0.0;
    this->current_speed = 0.0;

    this->target_distance = 0.0;
    this->moved_distance = 0.0;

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
    wb_motor_set_velocity(this->belt_motor, 0.0);
    this->current_speed = 0.0;

}

void running(){
    // Implement logic for Running mode
    wb_motor_set_position(this->belt_motor, INFINITY);
    wb_motor_set_velocity(this->belt_motor, this->target_speed);

    this->current_speed = this->target_speed;

}

