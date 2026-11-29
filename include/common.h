#ifndef COMMON_H
#define COMMON_H
#define _POSIX_C_SOURCE 200809L
#include <semaphore.h>
#include <stdint.h>
#include <sys/types.h>

#define DEFAULT_ACCOUNTS 64
#define DEFAULT_TELLERS 8
#define DEFAULT_OPS 20000
#define SHM_NAME "/cse325_g6_bank"
#define GLOBAL_SEM "/cse325_g6_global"
#define READY_SEM "/cse325_g6_ready"
#define ACC_PREFIX "/cse325_g6_acc_"
#define MAX_ACCOUNTS 1024
#define MAX_TELLERS 128
#define INITIAL_BALANCE 10000LL

typedef enum { MODE_NOSYNC, MODE_GLOBAL, MODE_NAIVE, MODE_ORDERED, MODE_TRYLOCK, MODE_MONITOR } mode_t_g6;

typedef struct { sem_t sem; int count; } cond_t_g6;
typedef struct { sem_t mutex, next; int next_count; } monitor_t_g6;
typedef struct {
    int accounts, tellers, stop;
    long long balance[MAX_ACCOUNTS];
    unsigned long long done, refused, retries, audit_failures, violations;
    unsigned long long teller_done[MAX_TELLERS];
    int waiting[MAX_TELLERS];
    uint64_t last_progress_ns;
    monitor_t_g6 monitor;
    cond_t_g6 funds[MAX_ACCOUNTS];
} bank_shared_t;

int parse_mode(const char *s, mode_t_g6 *m);
const char *mode_name(mode_t_g6 m);
uint64_t now_ns(void);
int bank_attach(bank_shared_t **b, sem_t **global, sem_t **ready, sem_t *acc[MAX_ACCOUNTS]);
void bank_detach(bank_shared_t *b, sem_t *global, sem_t *ready, sem_t *acc[MAX_ACCOUNTS]);
void monitor_init(monitor_t_g6 *m);
void monitor_enter(monitor_t_g6 *m);
void monitor_leave(monitor_t_g6 *m);
void cond_init(cond_t_g6 *c);
void cond_wait_g6(monitor_t_g6 *m, cond_t_g6 *c);
void cond_signal_g6(monitor_t_g6 *m, cond_t_g6 *c);
int cond_timedwait_g6(monitor_t_g6 *m, cond_t_g6 *c, long ms);
#endif
