/* The sound library's INTERRUP.H. On the PC `cli` keeps the timer's and the sound card's interrupt out
 * while a list is changed. Here those run on other threads, and one lock keeps them out (port/src/timer.c). */
#ifndef COMPAT_INTERRUPT_H
#define COMPAT_INTERRUPT_H
void irq_lock(void);
void irq_unlock(void);
static inline unsigned long DisableInterrupts(void) { irq_lock(); return 0; }
static inline void RestoreInterrupts(unsigned long flags) { (void)flags; irq_unlock(); }
#endif
