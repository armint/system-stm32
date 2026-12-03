#pragma once

#include <cmsis_device.h>

#if defined(STM32L0) || defined(STM32G0) || defined(STM32C0)
// STM32L0, STM32G0 and STM32C0 processors have 32 interrupt vectors + 16 cortex-m vectors
#define VECTOR_TABLE_SIZE 48
#elif defined(STM32F1)
// STM32F103 medium density has 43 interrupt vectors + 16 cortex-m vectors
#define VECTOR_TABLE_SIZE 59
#elif defined(STM32H533xx) || defined(STM32H523xx)
// STM32H523/H533 have 133 interrupt vectors + 16 cortex-m vectors
#define VECTOR_TABLE_SIZE 149
#endif

namespace Interrupt {

typedef void (*Handler_t)();

using AdvancedHandler_t = void (*)(void *);


void handlerWithArgument();

void connectHandler(IRQn_Type IRQn, Handler_t handler);

void connectHandler(IRQn_Type IRQn, AdvancedHandler_t handler, void *arg);

void releaseHandler(IRQn_Type IRQn);

AdvancedHandler_t getAdvancedHandler(IRQn_Type irq);

Handler_t getHandler(IRQn_Type irq);

// Helper to bind a class member function to an interrupt using AdvancedHandler_t
template <typename T, void (T::*Method)()>
static inline void _memberThunk(void *arg) {
   (static_cast<T *>(arg)->*Method)();
}

template <typename T, void (T::*Method)()>
static inline void connectMemberHandler(IRQn_Type IRQn, T &instance) {
   connectHandler(IRQn, &_memberThunk<T, Method>, static_cast<void *>(&instance));
}

class BlockingSection {
   // int16_t: the H5 has IRQ numbers above 127 (I3C2 is 131 and 132).
   int16_t irqn;

   public:
   explicit BlockingSection(IRQn_Type IRQn);

   // Not virtual: a virtual destructor adds a vtable and a deleting destructor, which pull in operator delete.
   ~BlockingSection();

   BlockingSection(const BlockingSection &) = delete;
   BlockingSection &operator=(const BlockingSection &) = delete;
};

// Inline, so that a build without LTO has no function call in each critical section.
class CriticalSection {
   uint32_t _state;

   public:
   CriticalSection()
      : _state(__get_PRIMASK()) {
      __disable_irq();
   }

   ~CriticalSection() {
      __set_PRIMASK(_state);
   }

   CriticalSection(const CriticalSection &) = delete;
   CriticalSection &operator=(const CriticalSection &) = delete;
};
} // namespace Interrupt
