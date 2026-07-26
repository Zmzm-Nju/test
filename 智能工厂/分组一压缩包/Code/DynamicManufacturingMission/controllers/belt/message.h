#ifndef MESSAGE_H
#define MESSAGE_H

#include "conveyorbelt.h"

// Must include MSG_SEND_TASK_COMPLETE
typedef enum {
    MSG_NONE,
    MSG_SEND_TASK_COMPLETE,
    MSG_UPDATE_SYSTEM_VARIABLES
} MessageType;

typedef struct {
    MessageType type;
    // Define your message here
    int i_params[5];
    float f_params[5];
} Message;

bool get_message(char* buffer);
void parse_message(const char* buffer, Message* msg);
void handle_message(const char* buffer);
void send_message(int agent_num, int* agents, const char* message);

void send_task_complete();
void update_system_variables();

#endif // MESSAGE_H
