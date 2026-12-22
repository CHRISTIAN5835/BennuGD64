#ifndef __PS4_LOG_H
#define __PS4_LOG_H
int ps4_log_initialize(void);
void ps4_log_write(const char *message);
void ps4_log_set_runtime_context(const char *process,unsigned int pid,unsigned int ip,unsigned int stack,unsigned int opcode);
#endif
