/*
 * LuminaOS Scheduler Header - Multi-Level Feedback Queue (MLFQ)
 */

#ifndef __SCHEDULER_H
#define __SCHEDULER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/*
 * Thread priorities
 */
typedef enum {
    PRIORITY_IDLE = 0,
    PRIORITY_LOW = 1,
    PRIORITY_NORMAL = 2,
    PRIORITY_HIGH = 3,
    PRIORITY_REALTIME = 4
} priority_t;

/*
 * Thread states
 */
typedef enum {
    THREAD_READY = 0,
    THREAD_RUNNING = 1,
    THREAD_BLOCKED = 2,
    THREAD_SLEEPING = 3,
    THREAD_ZOMBIE = 4,
    THREAD_DEAD = 5
} thread_state_t;

/*
 * Thread identifier
 */
typedef uint32_t tid_t;

/*
 * Thread entry point
 */
typedef void (*thread_entry_t)(void *);

/*
 * Thread context (saved on context switch)
 */
typedef struct {
    uint64_t rsp;
    uint64_t rbp;
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
} context_t;

/*
 * Thread structure
 */
typedef struct thread {
    /* Thread identification */
    tid_t tid;
    char name[32];

    /* Thread state */
    thread_state_t state;
    priority_t priority;

    /* MLFQ scheduling info */
    int level;
    uint64_t quantum;
    int64_t remaining_time;

    /* Timing */
    uint64_t cpu_time;
    uint64_t total_time;

    /* Execution context */
    context_t context;
    void *stack;
    size_t stack_size;

    /* Entry point */
    thread_entry_t entry;
    void *arg;

    /* Exit information */
    int exit_code;

    /* Parent/child relationships */
    struct thread *parent;
    struct thread **children;
    size_t child_count;

    /* Synchronization */
    void *wait_channel;

    /* Sleep */
    uint64_t sleep_until;

    /* Thread-local storage */
    uint64_t tls;

    /* Signal handling */
    uint64_t signal_mask;
    void *signal_handlers;

    /* Linked list */
    struct thread *next;
    struct thread *prev;
} thread_t;

/*
 * MLFQ Queue structure
 */
typedef struct {
    thread_t *head;
    thread_t *tail;
    size_t count;
    uint64_t quantum;
    spinlock_t lock;
} mlfq_queue_t;

/*
 * Scheduler state
 */
typedef struct {
    bool initialized;
    bool running;
    thread_t *current_thread;
    thread_t *idle_thread;
    thread_t *threads[MAX_THREADS];
    size_t thread_count;
    uint64_t cpu_usage[16];
    uint64_t context_switches;
    uint64_t total_runtime;
    uint64_t last_tick;
    uint64_t priority_boost;
    spinlock_t lock;
} scheduler_state_t;

/*
 * Scheduler statistics
 */
typedef struct {
    size_t thread_count;
    uint64_t context_switches;
    uint64_t total_runtime;
    size_t queue_counts[4];
} scheduler_stats_t;

/*
 * Scheduler functions
 */
int scheduler_init(void);
void scheduler_start(void);
void scheduler_tick(void);
void scheduler_get_stats(scheduler_stats_t *stats);

/*
 * Thread management
 */
thread_t *thread_create(const char *name, thread_entry_t entry, void *arg,
                        priority_t priority, size_t stack_size);
void thread_exit(int exit_code);
void thread_yield(void);
void thread_sleep(uint64_t ms);
void thread_wake(thread_t *thread);
void thread_block(void *channel);
void thread_unblock(void *channel);
int thread_set_priority(thread_t *thread, priority_t priority);

thread_t *thread_current(void);
thread_t *thread_get(tid_t tid);

/*
 * MLFQ internal functions
 */
void mlfq_add(thread_t *thread);
void mlfq_remove(thread_t *thread);

/*
 * External declarations
 */
extern void idle_thread_entry(void);

#endif /* __SCHEDULER_H */
