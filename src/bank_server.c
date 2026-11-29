#define _POSIX_C_SOURCE 200809L
#include "common.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static volatile sig_atomic_t stopping=0;
static void onint(int s){(void)s;stopping=1;}
int main(int argc,char **argv){
 int A=DEFAULT_ACCOUNTS,T=DEFAULT_TELLERS; for(int i=1;i<argc;i++){if(!strncmp(argv[i],"--accounts=",11))A=atoi(argv[i]+11);else if(!strncmp(argv[i],"--tellers=",10))T=atoi(argv[i]+10);else {fprintf(stderr,"usage: %s [--accounts=N] [--tellers=N]\n",argv[0]);return 2;}}
 if(A<2||A>MAX_ACCOUNTS||T<1||T>MAX_TELLERS){fprintf(stderr,"accounts must be 2..%d; tellers 1..%d\n",MAX_ACCOUNTS,MAX_TELLERS);return 2;}
 shm_unlink(SHM_NAME); sem_unlink(GLOBAL_SEM);sem_unlink(READY_SEM);
 int fd=shm_open(SHM_NAME,O_CREAT|O_EXCL|O_RDWR,0600);if(fd<0){perror("shm_open");return 1;} if(ftruncate(fd,sizeof(bank_shared_t))<0){perror("ftruncate");return 1;}
 bank_shared_t *b=mmap(NULL,sizeof(*b),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);close(fd);if(b==MAP_FAILED){perror("mmap");return 1;} memset(b,0,sizeof(*b));b->accounts=A;b->tellers=T;b->last_progress_ns=now_ns();
 for(int i=0;i<A;i++)b->balance[i]=INITIAL_BALANCE;
 monitor_init(&b->monitor);for(int i=0;i<A;i++)cond_init(&b->funds[i]);
 sem_t *g=sem_open(GLOBAL_SEM,O_CREAT|O_EXCL,0600,1),*r=sem_open(READY_SEM,O_CREAT|O_EXCL,0600,0);if(g==SEM_FAILED||r==SEM_FAILED){perror("sem_open");return 1;}
 for(int i=0;i<A;i++){char n[64];snprintf(n,sizeof n,"%s%d",ACC_PREFIX,i);sem_unlink(n);if(sem_open(n,O_CREAT|O_EXCL,0600,1)==SEM_FAILED){perror("account sem_open");return 1;}}
 signal(SIGINT,onint);signal(SIGTERM,onint);sem_post(r);printf("bank_server ready: accounts=%d tellers=%d initial_total=%lld Tk\n",A,T,(long long)A*INITIAL_BALANCE);fflush(stdout);
 while(!stopping){struct timespec pause={0,100000000L};nanosleep(&pause,NULL);if(b->done && now_ns()-b->last_progress_ns>1000000000ULL){fprintf(stderr,"DEADLOCK watchdog: no completed transfer for 1 second; waiting tellers:");for(int i=0;i<T;i++)if(b->waiting[i])fprintf(stderr," %d",i);fprintf(stderr,"\n");b->last_progress_ns=now_ns();}}
 long long total=0;for(int i=0;i<A;i++)total+=b->balance[i];printf("FINAL total=%lld Tk done=%llu refused=%llu retries=%llu audit_failures=%llu\n",total,b->done,b->refused,b->retries,b->audit_failures);
 sem_close(g);sem_close(r);sem_unlink(GLOBAL_SEM);sem_unlink(READY_SEM);for(int i=0;i<A;i++){char n[64];snprintf(n,sizeof n,"%s%d",ACC_PREFIX,i);sem_unlink(n);}shm_unlink(SHM_NAME);munmap(b,sizeof(*b));return 0;
}
