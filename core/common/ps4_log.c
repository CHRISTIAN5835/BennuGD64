/* Persistent PS4 stdout/stderr and detailed fatal-signal diagnostics. */
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ps4_log.h"
#define PS4_LOG_PATH "/data/bennugd64/bgdi.log"
#define PS4_CONTEXT_NAME_SIZE 64
static volatile sig_atomic_t handling_fatal_signal;
static int ps4_log_fd = -1;
static volatile sig_atomic_t context_valid, context_pid, context_ip, context_stack, context_opcode;
static char context_process[PS4_CONTEXT_NAME_SIZE] = "?";
static void ps4_log_write_bytes(const char *data,size_t size){if(ps4_log_fd<0||!data||!size)return;(void)write(ps4_log_fd,data,size);(void)fsync(ps4_log_fd);}
void ps4_log_write(const char *message){if(!message)return;ps4_log_write_bytes(message,strlen(message));ps4_log_write_bytes("\n",1);}
void ps4_log_set_runtime_context(const char *process,unsigned int pid,unsigned int ip,unsigned int stack,unsigned int opcode){size_t i=0;if(process){while(i+1<sizeof(context_process)&&process[i]){context_process[i]=process[i];++i;}}context_process[i]='\0';context_pid=(sig_atomic_t)pid;context_ip=(sig_atomic_t)ip;context_stack=(sig_atomic_t)stack;context_opcode=(sig_atomic_t)opcode;context_valid=1;}
static size_t append_text(char*out,size_t at,size_t cap,const char*s){while(*s&&at<cap)out[at++]=*s++;return at;}
static size_t append_uint(char*out,size_t at,size_t cap,unsigned long v){char d[24];size_t n=0;do{d[n++]=(char)('0'+v%10);v/=10;}while(v&&n<sizeof(d));while(n&&at<cap)out[at++]=d[--n];return at;}
static size_t append_hex(char*out,size_t at,size_t cap,uintptr_t v){static const char h[]="0123456789abcdef";char d[2*sizeof(uintptr_t)];size_t n=0;do{d[n++]=h[v&15U];v>>=4;}while(v&&n<sizeof(d));while(n&&at<cap)out[at++]=d[--n];return at;}
static void ps4_log_fatal_signal(int sig,siginfo_t*info,void*context){char line[320];size_t n=0;(void)context;if(handling_fatal_signal)_exit(128+sig);handling_fatal_signal=1;n=append_text(line,n,sizeof(line),"bgdi: fatal signal ");n=append_uint(line,n,sizeof(line),(unsigned long)sig);n=append_text(line,n,sizeof(line)," code=");n=append_uint(line,n,sizeof(line),(unsigned long)(info?info->si_code:0));n=append_text(line,n,sizeof(line)," fault_address=0x");n=append_hex(line,n,sizeof(line),(uintptr_t)(info?info->si_addr:NULL));if(context_valid){n=append_text(line,n,sizeof(line),"\nSORR CRASH CONTEXT: process=");n=append_text(line,n,sizeof(line),context_process);n=append_text(line,n,sizeof(line)," pid=");n=append_uint(line,n,sizeof(line),(unsigned long)context_pid);n=append_text(line,n,sizeof(line)," ip=");n=append_uint(line,n,sizeof(line),(unsigned long)context_ip);n=append_text(line,n,sizeof(line)," stack_slots=");n=append_uint(line,n,sizeof(line),(unsigned long)context_stack);n=append_text(line,n,sizeof(line)," opcode=");n=append_uint(line,n,sizeof(line),(unsigned long)context_opcode);}if(n<sizeof(line))line[n++]='\n';if(ps4_log_fd>=0)(void)write(ps4_log_fd,line,n);_exit(128+sig);}
static void ps4_log_install_signal_handlers(void){struct sigaction a;memset(&a,0,sizeof(a));sigemptyset(&a.sa_mask);a.sa_sigaction=ps4_log_fatal_signal;a.sa_flags=SA_SIGINFO;sigaction(SIGABRT,&a,NULL);sigaction(SIGBUS,&a,NULL);sigaction(SIGFPE,&a,NULL);sigaction(SIGILL,&a,NULL);sigaction(SIGSEGV,&a,NULL);}
int ps4_log_initialize(void){mkdir("/data",0777);mkdir("/data/bennugd64",0777);ps4_log_fd=open(PS4_LOG_PATH,O_WRONLY|O_CREAT|O_TRUNC|O_APPEND,0666);if(ps4_log_fd<0)return-1;ps4_log_write("bgdi: low-level log started");ps4_log_install_signal_handlers();freopen(PS4_LOG_PATH,"a",stderr);freopen(PS4_LOG_PATH,"a",stdout);setvbuf(stdout,NULL,_IONBF,0);setvbuf(stderr,NULL,_IONBF,0);ps4_log_write("bgdi: stdio redirect returned");return 0;}
