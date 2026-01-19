/*
 * LuminaOS Scheduler - Multi-Level Feedback Queue (MLFQ)
 * Based on Silberschatz, Galvin, Gagne - Operating System Concepts
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include "kernel/sched/scheduler.h"
#include "kernel/arch/x86_64/cpu_bits.h"
#include "kernel/mm/memory.h"

/* Maximum number of threads */
#define MAX_THREADS        256

/* MLFQ configuration */
#define MLFQ_LEVELS        4
#define QUANTUM_LEVELS     { 4, 8, 16, 32 }  /* Time slices in milliseconds */
#define PRIORITY_BOOST     100   /* Priority boost interval in ms */

/* Thread states */
const char *thread_state_names[] = {
    "READY", "RUNNING", "BLOCKED", "SLEEPING", "ZOMBIE", "DEAD"
};

/* Thread priority names */
const char *priority_names[] = {
    "IDLE", "LOW", "NORMAL", "HIGH", "REALTIME"
};

/* Global scheduler state */
static scheduler_state_t scheduler = {
    .initialized = false,
    .running = false,
    .current_thread = NULL,
    .threads = {NULL},
    .thread_count = 0,
    .cpu_usage = {0},
    .context_switches = 0,
    .total_runtime = 0,
    .last_tick = 0,
    .priority_boost = 0
};

/* MLFQ queues */
static mlfq_queue_t mlfq[MLFQ_LEVELS];

/* Idle thread */
static thread_t idle_thread;

/*
 * Get current time in milliseconds
 */
static uint64_t get_tick_count(void) {
    /* TODO: Use HPET or PIT for timing */
    return 0;
}

/*
 * Initialize the scheduler
 */
int scheduler_init(void) {
    if (scheduler.initialized) {
        return -1;
    }

    /* Initialize MLFQ queues */
    for (int i = 0; i < MLFQ_LEVELS; i++) {
        mlfq[i].head = NULL;
        mlfq[i].tail = NULL;
        mlfq[i].count = 0;
        mlfq[i].quantum = QUANTUM_LEVELS[i];
        spinlock_init(&mlfq[i].lock);
    }

    /* Initialize thread list */
    for (size_t i = 0; i < MAX_THREADS; i++) {
        scheduler.threads[i] = NULL;
    }

    /* Create idle thread */
    memset(&idle_thread, 0, sizeof(thread_t));
    strncpy(idle_thread.name, "idle", sizeof(idle_thread.name) - 1);
    idle_thread.state = THREAD_READY;
    idle_thread.priority = PRIORITY_IDLE;
    idle_thread.level = MLFQ_LEVELS - 1;
    idle_thread.time_slice = mlfq[idle_thread.level].quantum;
    idle_thread.remaining_time = idle_thread.time_slice;
    idle_thread.cpu_time = 0;
    idle_thread.total_time = 0;
    idle_thread.context.rsp = 0;
    idle_thread.context.rbp = 0;

    scheduler.idle_thread = &idle_thread;
    scheduler.current_thread = &idle_thread;
    scheduler.thread_count = 1;
    scheduler.initialized = true;

    /* Initialize scheduler lock */
    spinlock_init(&scheduler.lock);

    return 0;
}

/*
 * Start the scheduler (enable context switching)
 */
void scheduler_start(void) {
    if (!scheduler.initialized) {
        return;
    }

    scheduler.running = true;

    /* Enable interrupts */
    sti();

    /* Start the idle thread */
    thread_start(idle_thread_entry);

    /* Should never return */
    for (;;) {
        hlt();
    }
}

/*
 * Idle thread entry point
 */
void idle_thread_entry(void) {
    for (;;) {
        hlt();
    }
}

/*
 * Create a new thread
 */
thread_t *thread_create(const char *name, thread_entry_t entry, void *arg,
                        priority_t priority, size_t stack_size) {
    if (scheduler.thread_count >= MAX_THREADS) {
        return NULL;
    }

    /* Allocate thread structure */
    thread_t *thread = kmalloc(sizeof(thread_t));
    if (!thread) {
        return NULL;
    }

    /* Allocate stack */
    thread->stack = kmalloc(stack_size);
    if (!thread->stack) {
        kfree(thread);
        return NULL;
    }

    /* Initialize thread structure */
    memset(thread, 0, sizeof(thread_t));
    strncpy(thread->name, name, sizeof(thread->name) - 1);
    thread->state = THREAD_READY;
    thread->priority = priority;
    thread->level = 0;  /* Start at highest priority level */
    thread->quantum = mlfq[thread->level].quantum;
    thread->time_slice = thread->quantum;
    thread->remaining_time = thread->time_slice;
    thread->cpu_time = 0;
    thread->total_time = 0;
    thread->entry = entry;
    thread->arg = arg;
    thread->exit_code = 0;
    thread->parent = NULL;
    thread->children = NULL;
    thread->child_count = 0;
    thread->wait_channel = NULL;
    thread->sleep_until = 0;
    thread->tls = 0;
    thread->signal_mask = 0;
    thread->signal_handlers = NULL;

    /* Set up stack for context switch */
    thread->context.rsp = (uint64_t)thread->stack + stack_size - 16;
    thread->context.rbp = 0;

    /* Push return address (0 for initial context) */
    *(uint64_t *)(thread->context.rsp) = 0;

    /* Find free slot in thread table */
    for (size_t i = 0; i < MAX_THREADS; i++) {
        if (scheduler.threads[i] == NULL) {
            scheduler.threads[i] = thread;
            thread->tid = i;
            break;
        }
    }

    /* Add to highest priority MLFQ queue */
    mlfq_add(thread);

    scheduler.thread_count++;

    return thread;
}

/*
 * Add thread to MLFQ queue
 */
void mlfq_add(thread_t *thread) {
    if (!thread) {
        return;
    }

    int level = thread->level;

    spinlock_acquire(&mlfq[level].lock);

    /* Add to tail of queue */
    thread->next = NULL;
    thread->prev = mlfq[level].tail;

    if (mlfq[level].tail) {
        mlfq[level].tail->next = thread;
    } else {
        mlfq[level].head = thread;
    }

    mlfq[level].tail = thread;
    mlfq[level].count++;

    spinlock_release(&mlfq[level].lock);
}

/*
 * Remove thread from MLFQ queue
 */
void mlfq_remove(thread_t *thread) {
    if (!thread) {
        return;
    }

    int level = thread->level;
    spinlock_acquire(&mlfq[level].lock);

    /* Remove from queue */
    if (thread->prev) {
        thread->prev->next = thread->next;
    } else {
        mlfq[level].head = thread->next;
    }

    if (thread->next) {
        thread->next->prev = thread->prev;
    } else {
        mlfq[level].tail = thread->prev;
    }

    thread->prev = NULL;
    thread->next = NULL;
    mlfq[level].count--;

    spinlock_release(&mlfq[level].lock);
}

/*
 * Get next thread to run (MLFQ selection)
 */
static thread_t *mlfq_select(void) {
    /* Check all queues from highest to lowest priority */
    for (int i = 0; i < MLFQ_LEVELS; i++) {
        spinlock_acquire(&mlfq[i].lock);

        if (mlfq[i].head) {
            thread_t *thread = mlfq[i].head;
            spinlock_release(&mlfq[i].lock);
            return thread;
        }

        spinlock_release(&mlfq[i].lock);
    }

    /* No ready threads, run idle */
    return scheduler.idle_thread;
}

/*
 * Priority boost - aging mechanism
 */
static void mlfq_boost(void) {
    /* Boost all threads to highest priority */
    for (int i = 0; i < MLFQ_LEVELS; i++) {
        spinlock_acquire(&mlfq[i].lock);

        thread_t *thread = mlfq[i].head;
        while (thread) {
            thread->level = 0;
            thread->time_slice = mlfq[0].quantum;
            thread = thread->next;
        }

        spinlock_release(&mlfq[i].lock);
    }

    /* Recursively reinsert threads at correct levels */
    for (size_t i = 0; i < MAX_THREADS; i++) {
        if (scheduler.threads[i] &&
            scheduler.threads[i]->state == THREAD_READY) {
            mlfq_remove(scheduler.threads[i]);
            scheduler.threads[i]->level = 0;
            mlfq_add(scheduler.threads[i]);
        }
    }

    scheduler.priority_boost = get_tick_count();
}

/*
 * Demote thread to lower priority
 */
static void mlfq_demote(thread_t *thread) {
    if (thread->level < MLFQ_LEVELS - 1) {
        thread->level++;
        thread->time_slice = mlfq[thread->level].quantum;
    }
}

/*
 * Context switch to a new thread
 */
void context_switch(thread_t *new_thread) {
    if (!new_thread) {
        return;
    }

    thread_t *old_thread = scheduler.current_thread;

    /* Save current thread state */
    if (old_thread && old_thread->state == THREAD_RUNNING) {
        old_thread->state = THREAD_READY;
        old_thread->context.rsp = read_rsp();
        old_thread->context.rbp = read_rbp();

        /* Re-add to appropriate queue */
        if (old_thread->remaining_time <= 0) {
            /* Time slice expired, demote */
            mlfq_demote(old_thread);
        }
        mlfq_add(old_thread);
    }

    /* Set new thread as running */
    new_thread->state = THREAD_RUNNING;
    new_thread->remaining_time = new_thread->time_slice;

    /* Remove from queue */
    mlfq_remove(new_thread);

    /* Update current thread */
    scheduler.current_thread = new_thread;
    scheduler.context_switches++;

    /* Switch stack and jump to thread */
    write_rsp(new_thread->context.rsp);
    write_rbp(new_thread->context.rbp);

    /* Update FPU state if needed */
    /* TODO: Save/restore FPU/SSE state */
}

/*
 * Yield the CPU to another thread
 */
void thread_yield(void) {
    spinlock_acquire(&scheduler.lock);

    thread_t *current = scheduler.current_thread;
    if (!current) {
        spinlock_release(&scheduler.lock);
        return;
    }

    /* Check for priority boost */
    if (get_tick_count() - scheduler.priority_boost > PRIORITY_BOOST) {
        mlfq_boost();
    }

    /* Select next thread */
    thread_t *next = mlfq_select();

    /* Switch context */
    context_switch(next);

    spinlock_release(&scheduler.lock);
}

/*
 * Sleep for specified milliseconds
 */
void thread_sleep(uint64_t ms) {
    thread_t *current = scheduler.current_thread;
    if (!current) {
        return;
    }

    current->state = THREAD_SLEEPING;
    current->sleep_until = get_tick_count() + ms;

    /* Remove from MLFQ queue */
    mlfq_remove(current);

    /* Yield immediately */
    thread_yield();
}

/*
 * Wake up a sleeping thread
 */
void thread_wake(thread_t *thread) {
    if (!thread || thread->state != THREAD_SLEEPING) {
        return;
    }

    thread->state = THREAD_READY;
    thread->sleep_until = 0;

    /* Re-add to MLFQ queue at current level */
    mlfq_add(thread);
}

/*
 * Block current thread on a channel
 */
void thread_block(void *channel) {
    thread_t *current = scheduler.current_thread;
    if (!current) {
        return;
    }

    current->state = THREAD_BLOCKED;
    current->wait_channel = channel;

    /* Remove from MLFQ queue */
    mlfq_remove(current);

    thread_yield();
}

/*
 * Unblock threads waiting on a channel
 */
void thread_unblock(void *channel) {
    for (size_t i = 0; i < MAX_THREADS; i++) {
        thread_t *thread = scheduler.threads[i];
        if (thread && thread->state == THREAD_BLOCKED &&
            thread->wait_channel == channel) {
            thread->state = THREAD_READY;
            thread->wait_channel = NULL;
            mlfq_add(thread);
        }
    }
}

/*
 * Terminate current thread
 */
void thread_exit(int exit_code) {
    thread_t *current = scheduler.current_thread;
    if (!current) {
        return;
    }

    spinlock_acquire(&scheduler.lock);

    current->state = THREAD_ZOMBIE;
    current->exit_code = exit_code;

    /* Remove from MLFQ queue */
    mlfq_remove(current);

    /* Wake parent if waiting */
    if (current->parent && current->parent->state == THREAD_BLOCKED) {
        thread_wake(current->parent);
    }

    scheduler.thread_count--;

    /* Free resources if marked for cleanup */
    if (current->state == THREAD_DEAD) {
        kfree(current->stack);
        kfree(current);
    }

    spinlock_release(&scheduler.lock);

    /* Yield to another thread */
    thread_yield();
}

/*
 * Get current thread
 */
thread_t *thread_current(void) {
    return scheduler.current_thread;
}

/*
 * Get thread by TID
 */
thread_t *thread_get(tid_t tid) {
    if (tid >= MAX_THREADS) {
        return NULL;
    }
    return scheduler.threads[tid];
}

/*
 * Timer tick handler (called by PIT/APIC)
 */
void scheduler_tick(void) {
    thread_t *current = scheduler.current_thread;
    if (!current) {
        return;
    }

    scheduler.total_runtime++;

    if (current->state == THREAD_RUNNING) {
        current->cpu_time++;
        current->total_time++;
        current->remaining_time--;

        /* Update per-CPU usage */
        scheduler.cpu_usage[0]++;

        /* Check for time slice expiration */
        if (current->remaining_time <= 0) {
            thread_yield();
        }
    }

    /* Check for sleeping threads */
    uint64_t now = get_tick_count();
    for (size_t i = 0; i < MAX_THREADS; i++) {
        thread_t *thread = scheduler.threads[i];
        if (thread && thread->state == THREAD_SLEEPING &&
            now >= thread->sleep_until) {
            thread_wake(thread);
        }
    }
}

/*
 * Set thread priority
 */
int thread_set_priority(thread_t *thread, priority_t priority) {
    if (!thread || priority < PRIORITY_IDLE || priority > PRIORITY_REALTIME) {
        return -1;
    }

    spinlock_acquire(&scheduler.lock);

    /* Remove from current queue */
    mlfq_remove(thread);

    /* Update priority */
    thread->priority = priority;

    /* Add to appropriate queue */
    mlfq_add(thread);

    spinlock_release(&scheduler.lock);

    return 0;
}

/*
 * Get scheduler statistics
 */
void scheduler_get_stats(scheduler_stats_t *stats) {
    if (!stats) {
        return;
    }

    stats->thread_count = scheduler.thread_count;
    stats->context_switches = scheduler.context_switches;
    stats->total_runtime = scheduler.total_runtime;

    for (int i = 0; i < MLFQ_LEVELS; i++) {
        stats->queue_counts[i] = mlfq[i].count;
    }
}
