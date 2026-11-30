/* One load, one store and one increment of an atomic 32 bit word for each memory order, so
   that the disassembly shows what each order costs on a Cortex-M4. */
#include <stdatomic.h>
#include <stdint.h>

atomic_uint_least32_t word;

uint32_t load_relaxed(void) { return atomic_load_explicit(&word, memory_order_relaxed); }
uint32_t load_acquire(void) { return atomic_load_explicit(&word, memory_order_acquire); }
uint32_t load_seq_cst(void) { return atomic_load_explicit(&word, memory_order_seq_cst); }

void store_relaxed(uint32_t v) { atomic_store_explicit(&word, v, memory_order_relaxed); }
void store_release(uint32_t v) { atomic_store_explicit(&word, v, memory_order_release); }
void store_seq_cst(uint32_t v) { atomic_store_explicit(&word, v, memory_order_seq_cst); }

uint32_t add_relaxed(void) { return atomic_fetch_add_explicit(&word, 1u, memory_order_relaxed); }
uint32_t add_acq_rel(void) { return atomic_fetch_add_explicit(&word, 1u, memory_order_acq_rel); }
uint32_t add_seq_cst(void) { return atomic_fetch_add_explicit(&word, 1u, memory_order_seq_cst); }

void signal_fence(void) { atomic_signal_fence(memory_order_seq_cst); }
void thread_fence(void) { atomic_thread_fence(memory_order_seq_cst); }
