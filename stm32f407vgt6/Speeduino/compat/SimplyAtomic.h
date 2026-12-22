/**
 * SimplyAtomic.h - Stub minimo da lib SimplyAtomic.
 *
 * O Speeduino usa apenas o macro ATOMIC() { ... } (bloco atomico). Aqui ele
 * e implementado com um guard C++17 que desliga/religa IRQs via PRIMASK.
 */
#ifndef SIMPLYATOMIC_H_STUB
#define SIMPLYATOMIC_H_STUB

#include <stdint.h>
#include "stm32f4xx.h"

class AtomicGuard {
public:
  inline AtomicGuard() noexcept : m(__get_PRIMASK()) { __disable_irq(); }
  inline ~AtomicGuard() noexcept { __set_PRIMASK(m); }
  AtomicGuard(const AtomicGuard&) = delete;
  AtomicGuard& operator=(const AtomicGuard&) = delete;
private:
  uint32_t m;
};

// if-init (C++17): o guard vive durante o corpo do bloco ATOMIC() { ... }.
#define ATOMIC() if (::AtomicGuard __atomic_guard__; true)

namespace SimplyAtomic {
  using ::AtomicGuard;
}

#endif // SIMPLYATOMIC_H_STUB
