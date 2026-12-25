/* timer.c: the PC's timer. TS_* stands in for the sound library's task manager (src/ass/TASK_MAN.C),
 * which reprograms the timer chip and calls each task from its interrupt. The game's clocks are such
 * tasks (`ticks` at 136 Hz, `racetime` at 10 Hz, `ticks3` at 1 Hz) and so are the song and its fade. */
#include "port.h"
#include "task_man.h"

#define TASKS 16

static struct { task task; bool used; uint64_t due; } tasks[TASKS];
static SDL_Mutex *lock;                 /* the interrupt flag. SDL's locks can be taken again by their owner. */

void irq_lock(void) { SDL_LockMutex(lock); }
void irq_unlock(void) { SDL_UnlockMutex(lock); }

/* 0x409eb, 0x409ed: `cli` and `sti` on their own, around the serial port's setup, which is not there */
void disable_ints(void) {}
void enable_ints(void) {}

task *TS_ScheduleTask(void (*function)(task *), int rate, int priority, void *data)
{
    task *t = NULL;

    irq_lock();
    for (int i = 0; i < TASKS && !t; i++)
        if (!tasks[i].used) {
            t = &tasks[i].task;
            SDL_zerop(t);
            t->TaskService = function;
            t->data = data;
            t->rate = rate;
            t->priority = priority;
            tasks[i].used = true;
        }
    irq_unlock();
    return t;
}

void TS_Dispatch(void)
{
    irq_lock();
    for (int i = 0; i < TASKS; i++)
        if (tasks[i].used && !tasks[i].task.active) {
            tasks[i].task.active = 1;
            tasks[i].due = SDL_GetTicksNS();
        }
    irq_unlock();
}

void TS_SetTaskRate(task *t, int rate)
{
    irq_lock();
    t->rate = rate;
    irq_unlock();
}

int TS_Terminate(task *t)               /* a task may end itself: its memory stays */
{
    int status = TASK_Warning;

    irq_lock();
    for (int i = 0; i < TASKS; i++)
        if (tasks[i].used && &tasks[i].task == t) {
            tasks[i].used = false;
            status = TASK_Ok;
        }
    irq_unlock();
    return status;
}

SDL_NORETURN static int SDLCALL timer_thread(void *unused)
{
    (void)unused;
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_HIGH);
    for (;;) {
        uint64_t now = SDL_GetTicksNS();

        irq_lock();
        for (int i = 0; i < TASKS; i++) {
            if (tasks[i].due + 250000000 < now)         /* the computer slept, or a debugger had it */
                tasks[i].due = now;
            while (tasks[i].used && tasks[i].task.active && tasks[i].due <= now) {
                tasks[i].due += SDL_NS_PER_SECOND / (uint64_t)SDL_max(tasks[i].task.rate, 1);
                tasks[i].task.TaskService(&tasks[i].task);
            }
        }
        irq_unlock();
        script_run(now);
        audio_record(now);
        SDL_DelayNS(500000);
    }
}

void timer_start(void)
{
    lock = SDL_CreateMutex();
    if (!SDL_CreateThread(timer_thread, "timer", NULL))
        die("%s", SDL_GetError());
}
