#define _POSIX_C_SOURCE 200809L
#include "common.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

int parse_mode(const char *s, mode_t_g6 *m) {
    const char *names[] = {"nosync","global","naive","ordered","trylock","monitor"};
    for (int i=0;i<6;i++) if (!strcmp(s,names[i])) { *m=(mode_t_g6)i; return 0; }
    return -1;
}
const char *mode_name(mode_t_g6 m) { static const char *n[]={"nosync","global","naive","ordered","trylock","monitor"}; return n[(int)m]; }
uint64_t now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return (uint64_t)t.tv_sec*1000000000ULL+(uint64_t)t.tv_nsec; }
int bank_attach(bank_shared_t **b, sem_t **global, sem_t **ready, sem_t *acc[MAX_ACCOUNTS]) {
    int fd=shm_open(SHM_NAME,O_RDWR,0600); if(fd<0) return -1;
    void *p=mmap(NULL,sizeof(bank_shared_t),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0); close(fd); if(p==MAP_FAILED)return -1; *b=p;
    *global=sem_open(GLOBAL_SEM,0); *ready=sem_open(READY_SEM,0); if(*global==SEM_FAILED||*ready==SEM_FAILED)return -1;
    if(sem_wait(*ready)<0) return -1;
    sem_post(*ready);
    for(int i=0;i<(*b)->accounts;i++){ char n[64]; snprintf(n,sizeof n,"%s%d",ACC_PREFIX,i); acc[i]=sem_open(n,0); if(acc[i]==SEM_FAILED)return -1; }
    return 0;
}
void bank_detach(bank_shared_t *b, sem_t *global, sem_t *ready, sem_t *acc[MAX_ACCOUNTS]) {
    if(b && b!=MAP_FAILED) munmap(b,sizeof(*b));
    if(global && global!=SEM_FAILED) sem_close(global);
    if(ready && ready!=SEM_FAILED) sem_close(ready);
    for(int i=0;i<MAX_ACCOUNTS;i++)if(acc[i]&&acc[i]!=SEM_FAILED)sem_close(acc[i]);
}
void monitor_init(monitor_t_g6 *m){sem_init(&m->mutex,1,1);sem_init(&m->next,1,0);m->next_count=0;}
void monitor_enter(monitor_t_g6 *m){sem_wait(&m->mutex);}
void monitor_leave(monitor_t_g6 *m){if(m->next_count>0)sem_post(&m->next);else sem_post(&m->mutex);}
void cond_init(cond_t_g6 *c){sem_init(&c->sem,1,0);c->count=0;}
void cond_wait_g6(monitor_t_g6 *m,cond_t_g6 *c){c->count++;if(m->next_count>0)sem_post(&m->next);else sem_post(&m->mutex);sem_wait(&c->sem);c->count--;}
void cond_signal_g6(monitor_t_g6 *m,cond_t_g6 *c){if(c->count>0){m->next_count++;sem_post(&c->sem);sem_wait(&m->next);m->next_count--;}}
int cond_timedwait_g6(monitor_t_g6 *m,cond_t_g6 *c,long ms){
    struct timespec ts; clock_gettime(CLOCK_REALTIME,&ts); ts.tv_sec+=ms/1000; ts.tv_nsec+=(ms%1000)*1000000L; if(ts.tv_nsec>=1000000000L){ts.tv_sec++;ts.tv_nsec-=1000000000L;}
    c->count++; if(m->next_count>0)sem_post(&m->next);else sem_post(&m->mutex);
    int rc=sem_timedwait(&c->sem,&ts);
    if(rc==0){c->count--;return 0;}
    /* Timeout: reacquire monitor before returning. */
    sem_wait(&m->mutex); c->count--; return -1;
}
