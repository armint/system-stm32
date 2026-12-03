# system-stm32

system-stm32 is a C++ hardware layer for STM32 microcontrollers. It
contains the start-up code, the interrupt vector tables and register-level
peripheral drivers. It does not use the ST HAL or the LL drivers. It uses
only the CMSIS device headers.

## Purpose

The library is the lowest layer of a set of bare-metal firmware projects.
It gives these projects one C++ interface to the hardware:

- Small, direct drivers. Many functions are inline register accesses. The
  library uses no heap and no exceptions.
- One code base for many STM32 families. CMake selects the family code at
  configure time. Large family differences go into `src/families/`. Shared
  sources use `#if` mainly to test for a register or a register bit.
- Drivers that follow the hardware. When a family has a different
  peripheral (for example the STM32H5 SPI or ADC), its driver exposes the
  full function set of that peripheral. It does not copy the interface of
  an older family.

Higher layers are not in this library. For example, the USB driver sends
and receives packets only. Descriptors, standard requests and USB classes
are the job of the firmware above it.

## Supported families

| `STM32_FAMILY` | Core | Status |
|---|---|---|
| `STM32L0` | Cortex-M0+ | Supported. |
| `STM32G0` | Cortex-M0+ | Supported. CI builds STM32G071 and STM32G0B1. |
| `STM32WL` | Cortex-M4 | Supported. `GpioInterrupt` is not ported. |
| `STM32F1` | Cortex-M3 | Supported (STM32F103). EXTI, I2C, RTC and `GpioInterrupt` are not ported. |
| `STM32H5` | Cortex-M33 | Supported (STM32H533). EXTI, I2C and `GpioInterrupt` are not ported. See [STM32H5](docs/stm32h5.md). |
| `STM32C0` | Cortex-M0+ | Library builds (STM32C031). No test image, no RTC Wakeup Timer and no test on hardware. |

## Drivers

| Area | Drivers |
|---|---|
| Start-up | Reset handler, C/C++ runtime start, weak exception handlers, vector table per family |
| Clocks and power | `Rcc` (with clock recipes), `Crs`, `Pwr`, `SysTick`, `Iwdg`, `Dbg` |
| GPIO | `GpioPin`, `FastPin`, `Exti`, `GpioInterrupt` |
| Communication | `Usart`, `Spi`, `I2c`, USB full-speed device (`UsbDevice`) |
| Analog and timing | `Adc`, `Timer`, `Rtc`, `delaymS()` / `delayuS()`, `CycleCounter` (the DWT cycle counter, see [Cycle counter](docs/cycle-counter.md)) |
| Other | `Dma` (GPDMA on STM32H5), `Uid`, `Interrupt` (C++ member functions as interrupt handlers) |

## Quick start

Add the repository as a git submodule. Then add it to your CMake project:

```cmake
cmake_minimum_required(VERSION 3.20)
# Before project(): the toolchain file also reads STM32_FAMILY.
set(STM32_FAMILY STM32G0 CACHE STRING "")
set(STM32_DEVICE STM32G0B1xx CACHE STRING "")
project(my-firmware C CXX ASM)

add_subdirectory(dependencies/system-stm32)
add_executable(my-firmware main.cpp)
target_link_libraries(my-firmware PRIVATE system-stm32)
```

Configure with the ARM toolchain file and a build type:

```sh
cmake -B build \
    -D CMAKE_TOOLCHAIN_FILE=dependencies/system-stm32/cmake/gcc_arm.cmake \
    -D GCC_TOOLCHAIN_PREFIX=/opt/arm-gnu-toolchain \
    -D CMAKE_BUILD_TYPE=Release
```

The toolchain file puts the core flags (`-mcpu=...`) only into the flags
of the `Debug`, `Release` and `RelWithDebInfo` build types. Without a build
type, the compiler gets no core flags and the build fails.
Set `STM32_FAMILY` and `STM32_DEVICE` as cache entries (`CACHE STRING`) or
with `-D` on the command line. A plain `set()` has no effect on the first
configure. The library has `cmake_minimum_required(VERSION 3.20)`, so policy
CMP0126 is OLD. The `set(... CACHE ...)` call in the library then removes
the plain variable, and the build uses the defaults (STM32L0).

CMake gets the CMSIS headers for the family with `FetchContent`. You need
CMake 3.20 or later, an `arm-none-eabi-gcc` toolchain and C++17 or later.
For all options, see [Building and using system-stm32](docs/building.md).

## Repository layout

| Path | Contents |
|---|---|
| `src/peripherals/` | Drivers that more than one family shares. They can use `#if defined(<register bit>)` for small differences in a peripheral. |
| `src/peripherals/usbfs/` | The shared USB full-speed device core. |
| `src/families/stm32<family>/` | Family-specific drivers and the vector table. CMake adds only the directory of the active family to the include path. Thus `#include "Adc.h"` gives the correct driver. |
| `src/bare-metal/` | The runtime start and the default exception handlers. `SYSTEM_STM32_EXCLUDE_STARTUP=ON` removes them for an RTOS. `SYSTEM_STM32_FAULT_DUMP=OFF` removes the stack dump from the fault handlers. |
| `src/cmsis-plus/` | Cortex-M exception-handler declarations. |
| `src/delaybusywait*.cpp` | The delay functions. |
| `src/startup-hooks.h`, `src/initialize-hardware.cpp` | The hardware start-up hooks. The build always compiles them. |
| `src/syscalls.c`, `src/Timekeeping.cpp`, `src/cmsis_device.h` | Newlib system calls, time helpers, and the include of the CMSIS device header of the family. |
| `src/utils/` | Interrupt binding (`Interrupt`), `GpioInterrupt`, `hw::span` and helpers. |
| `ldscripts/` | Linker scripts for firmware and the test images: memory scripts per part, `sections.ld` and `libs.ld`. |
| `tests/host/` | Unit tests that run on the build machine with fake registers. |
| `tests/stm32f1/`, `tests/stm32h5/` | Test images for the STM32F1 and the STM32H5. |
| `svd/` | SVD register descriptions, for reference and debug tools. |
| `cmake/` | The ARM toolchain file and the package configuration. |

## Documentation

| Document | Contents |
|---|---|
| [Building and using system-stm32](docs/building.md) | Requirements, CMake variables, C++ standard, `hw::span`, linker scripts |
| [Bare-metal start-up and an external RTOS](docs/startup-and-rtos.md) | `src/bare-metal/`, start-up hooks, use with µOS++ |
| [Tests and CI](docs/testing.md) | CI jobs, test images, host tests |
| [GPIO and FastPin](docs/gpio.md) | STM32F1 GPIO, interrupt safety, fast direction switch |
| [USART](docs/usart.md) | Frame format, STM32F1 USART v1 |
| [USB](docs/usb.md) | HSI48 and CRS, the USB device driver |
| [Cycle counter](docs/cycle-counter.md) | `hw::CycleCounter`: the DWT cycle counter, families without it |
| [STM32F1](docs/stm32f1.md) | ADC, 72 MHz clock, backup registers |
| [STM32H5](docs/stm32h5.md) | H5 port: GPDMA, clocks, USART, SPI v2, ADC |

## Contributing

All work goes to the `main` branch through pull requests, bug fixes too.
The project has no releases yet. Use a commit of `main` in your submodule. For the code
format and the git blame setting, see [CONTRIBUTING.md](CONTRIBUTING.md).

## License

system-stm32 uses the MIT license. See [LICENSE](LICENSE).
Third-party files, for example in `src/cmsis-plus/` and `svd/`, keep the license in their file headers.
