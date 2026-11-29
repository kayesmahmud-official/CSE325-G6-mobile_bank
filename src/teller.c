#define _POSIX_C_SOURCE 200809L
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static void lock_pair(mode_t_g6 mode,int a,int b,sem_t *global,sem_t *acc[],bank_shared_t *s,int id){
 if(mode==MODE_GLOBAL){sem_wait(global);return;} if(mode==MODE_NOSYNC)return;
 if(mode==MODE_ORDERED){int x=a<b?a:b,y=a<b?b:a;sem_wait(acc[x]);sem_wait(acc[y]);return;}
 if(mode==MODE_TRYLOCK){for(;;){sem_wait(acc[a]);if(sem_trywait(acc[b])==0)return;sem_post(acc[a]);__sync_fetch_and_add(&s->retries,1);struct timespec t={0,(long)(1000000+(rand()%5000000))};nanosleep(&t,NULL);}}
 sem_wait(acc[a]);s->waiting[id]=1;sem_wait(acc[b]);s->waiting[id]=0;
}
static void unlock_pair(mode_t_g6 mode,int a,int b,sem_t *global,sem_t *acc[]){if(mode==MODE_GLOBAL){sem_post(global);return;}if(mode==MODE_NOSYNC)return;sem_post(acc[a]);sem_post(acc[b]);}
int main(int argc,char **argv){int id=0,ops=DEFAULT_OPS;mode_t_g6 mode=MODE_ORDERED;for(int i=1;i<argc;i++){if(!strncmp(argv[i],"--id=",5))id=atoi(argv[i]+5);else if(!strncmp(argv[i],"--ops=",6))ops=atoi(argv[i]+6);else if(!strncmp(argv[i],"--mode=",7)){if(parse_mode(argv[i]+7,&mode))return 2;}}
 bank_shared_t *s=NULL;sem_t *g=NULL,*r=NULL,*acc[MAX_ACCOUNTS]={0};if(bank_attach(&s,&g,&r,acc)){perror("bank_attach");return 1;}if(id<0||id>=s->tellers){fprintf(stderr,"invalid teller id\n");return 2;}srand((unsigned)(time(NULL)^(id*7919)));
 for(int k=0;k<ops&&!s->stop;k++){int a=rand()%s->accounts,b=rand()%s->accounts;while(b==a)b=rand()%s->accounts;long long x=1+rand()%500;
  if(mode==MODE_MONITOR){monitor_enter(&s->monitor);if(s->balance[a]<x){int rc=cond_timedwait_g6(&s->monitor,&s->funds[a],50);(void)rc;}if(s->balance[a]>=x){s->balance[a]-=x;s->balance[b]+=x;cond_signal_g6(&s->monitor,&s->funds[b]);__sync_fetch_and_add(&s->done,1);}else __sync_fetch_and_add(&s->refused,1);monitor_leave(&s->monitor);
  }else{lock_pair(mode,a,b,g,acc,s,id);if(s->balance[a]>=x){s->balance[a]-=x;s->balance[b]+=x;__sync_fetch_and_add(&s->done,1);}else __sync_fetch_and_add(&s->refused,1);unlock_pair(mode,a,b,g,acc);}
  s->last_progress_ns=now_ns();s->teller_done[id]++;
 }
 bank_detach(s,g,r,acc);return 0;
}
