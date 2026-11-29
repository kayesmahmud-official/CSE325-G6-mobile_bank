#define _POSIX_C_SOURCE 200809L
#include "common.h"
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static volatile sig_atomic_t stop_audit=0;
static void stop_handler(int sig){(void)sig;stop_audit=1;}
int main(int argc,char **argv){int every=5;mode_t_g6 mode=MODE_ORDERED;for(int i=1;i<argc;i++){if(!strncmp(argv[i],"--every=",8))every=atoi(argv[i]+8);else if(!strncmp(argv[i],"--mode=",7)){if(parse_mode(argv[i]+7,&mode))return 2;}}
 signal(SIGINT,stop_handler); signal(SIGTERM,stop_handler);
 bank_shared_t *s=NULL;sem_t *g=NULL,*r=NULL,*acc[MAX_ACCOUNTS]={0};if(bank_attach(&s,&g,&r,acc)){perror("bank_attach");return 1;}long long expected=(long long)s->accounts*INITIAL_BALANCE;
 for(int round=0;round<100000&&!s->stop&&!stop_audit;round++){long long total=0;
  if(mode==MODE_MONITOR){monitor_enter(&s->monitor);for(int i=0;i<s->accounts;i++)total+=s->balance[i];monitor_leave(&s->monitor);}
  else if(mode==MODE_GLOBAL){sem_wait(g);for(int i=0;i<s->accounts;i++)total+=s->balance[i];sem_post(g);}
  else {for(int i=0;i<s->accounts;i++)sem_wait(acc[i]);for(int i=0;i<s->accounts;i++)total+=s->balance[i];for(int i=s->accounts-1;i>=0;i--)sem_post(acc[i]);}
  if(total!=expected){__sync_fetch_and_add(&s->audit_failures,1);printf("AUDIT FAIL total=%lld expected=%lld\n",total,expected);}{struct timespec pause={0,(long)every*1000000L};nanosleep(&pause,NULL);}
 }
 bank_detach(s,g,r,acc);return 0;
}
