# -------- Toolchain --------
CC      := arm-none-eabi-gcc
GDB     := arm-none-eabi-gdb
READELF := arm-none-eabi-readelf
NM      := arm-none-eabi-nm
OBJDUMP := arm-none-eabi-objdump
RENODE  := renode

# -------- Target --------
# Board to build/debug/flash. stm32f103c8t6 is the real Blue Pill
# hardware; override with BOARD=stm32f103 for the Renode-only high-density
# variant, BOARD=stm32f411 for the Black Pill (STM32F411CEU6), or
# BOARD=stm32f405 for the STM32F405RGT6.
BOARD ?= stm32f103c8t6

# -------- Paths --------
BUILD_DIR := build
ELF       := $(BUILD_DIR)/rtos.elf
APP_SRC   ?= app/app.c

# CPU, the linker script, the per-board BSP directory, and which vendor
# CMSIS/LL tree to pull in all vary together per board -- BSP_DIR in
# particular is what lets the shared sections below (UART/MSPv2, SPI/IMU)
# resolve to the right board's driver files instead of a hardcoded path.
ifeq ($(BOARD),stm32f103)
CPU                   := cortex-m3
LD_SCRIPT             := linker/stm32f103.ld
BSP_DIR               := bsp/stm32f103
BSP_SRC               := $(BSP_DIR)/systick.c
RENODE_RUN_SCRIPT     := scripts/renode/stm32f103_run.resc
RENODE_DEBUG_SCRIPT   := scripts/renode/stm32f103_debug.resc
CMSIS_DEV_DIR         := third_party/cmsis_device_f1/include
LL_DIR                := third_party/stm32f1xx_ll
CHIP_CFLAGS           := -DSTM32F103xB
SYSTEM_SRC            := third_party/cmsis_device_f1/src/system_stm32f1xx.c
LL_SRC                := $(LL_DIR)/src/stm32f1xx_ll_i2c.c $(LL_DIR)/src/stm32f1xx_ll_spi.c \
                          $(LL_DIR)/src/stm32f1xx_ll_rcc.c $(LL_DIR)/src/stm32f1xx_ll_usart.c
else ifeq ($(BOARD),stm32f103c8t6)
CPU                   := cortex-m3
LD_SCRIPT             := linker/stm32f103c8t6.ld
BSP_DIR               := bsp/stm32f103
BSP_SRC               := $(BSP_DIR)/systick.c
RENODE_RUN_SCRIPT     := scripts/renode/stm32f103c8t6_run.resc
RENODE_DEBUG_SCRIPT   := scripts/renode/stm32f103c8t6_debug.resc
CMSIS_DEV_DIR         := third_party/cmsis_device_f1/include
LL_DIR                := third_party/stm32f1xx_ll
CHIP_CFLAGS           := -DSTM32F103xB
SYSTEM_SRC            := third_party/cmsis_device_f1/src/system_stm32f1xx.c
LL_SRC                := $(LL_DIR)/src/stm32f1xx_ll_i2c.c $(LL_DIR)/src/stm32f1xx_ll_spi.c \
                          $(LL_DIR)/src/stm32f1xx_ll_rcc.c $(LL_DIR)/src/stm32f1xx_ll_usart.c
else ifeq ($(BOARD),stm32f411)
CPU                   := cortex-m4
LD_SCRIPT             := linker/stm32f411.ld
BSP_DIR               := bsp/stm32f411
# rate_timer.c: TIM2 2kHz wake for the rate/PID task (see its header) --
# F411-only for now, the F405's TIM2 is claimed by DSHOT.
BSP_SRC               := $(BSP_DIR)/systick.c $(BSP_DIR)/rate_timer.c
RENODE_RUN_SCRIPT     := scripts/renode/stm32f411_run.resc
RENODE_DEBUG_SCRIPT   := scripts/renode/stm32f411_debug.resc
CMSIS_DEV_DIR         := third_party/cmsis_device_f4/include
LL_DIR                := third_party/stm32f4xx_ll
# Hardware FPU enabled, same recipe as stm32f405 below: this Cortex-M4F has
# the same fpv4-sp-d16 single-precision FPU, and OS_FPU_PRESENT turns on the
# CPACR enable in startup.c, the S16-S31 save/restore in port.c's PendSV,
# and the matching stack-frame init in kernel/task.c.
# FLIGHT_GYRO_FS_3200: this board's BMI270 caps at 3.2kHz ODR, so the
# flight gyro filter is retuned for it (see flight/src/flight_gyro.c);
# every other build (incl. stm32f405/ICM42688P) gets the upstream 8kHz
# tuning by default.
CHIP_CFLAGS           := -DSTM32F411xE -mfloat-abi=hard -mfpu=fpv4-sp-d16 -DOS_FPU_PRESENT -DFLIGHT_GYRO_FS_3200
SYSTEM_SRC            := third_party/cmsis_device_f4/src/system_stm32f4xx.c
# spi.c/uart.c/clock.c are hand-rolled raw-register code, not LL -- the LL
# driver tree is vendored for future use but nothing calls into it yet, so
# nothing from $(LL_DIR)/src goes into the build.
LL_SRC                :=
else ifeq ($(BOARD),stm32f405)
CPU                   := cortex-m4
LD_SCRIPT             := linker/stm32f405.ld
BSP_DIR               := bsp/stm32f405
# This board has no SWD pads, but does have a physical "FC/Receiver BOOT"
# button (see its own labeled pinout diagram) that forces the ROM DFU
# bootloader via real hardware BOOT0 -- that's the recovery path, so no
# software DFU-jump escape hatch is needed here.
BSP_SRC               := $(BSP_DIR)/systick.c
RENODE_RUN_SCRIPT     := scripts/renode/stm32f405_run.resc
RENODE_DEBUG_SCRIPT   := scripts/renode/stm32f405_debug.resc
CMSIS_DEV_DIR         := third_party/cmsis_device_f4/include
LL_DIR                := third_party/stm32f4xx_ll
# HSE_VALUE: 8MHz crystal (the usual choice on F405 boards), not the 25MHz
# default baked into the vendor headers -- LL_RCC_GetSystemClocksFreq() uses
# it to compute PCLK1/PCLK2 for the SPI/USART baud math in bsp/stm32f405,
# and it must match the M=8 divider in bsp/stm32f405/clock.c.
# -mfpu/-mfloat-abi=hard: this board's Cortex-M4F has a real single-precision
# FPU -- arch/arm_cm/startup.c enables CP10/CP11 in CPACR and
# arch/arm_cm/port.c's PendSV handler saves/restores S16-S31. OS_FPU_PRESENT
# gates both of those (and the matching stack-frame init in kernel/task.c);
# stm32f411 above enables the same thing, the F103 boards stay FPU-less.
CHIP_CFLAGS           := -DSTM32F405xx -DHSE_VALUE=8000000u -mfloat-abi=hard -mfpu=fpv4-sp-d16 -DOS_FPU_PRESENT
SYSTEM_SRC            := third_party/cmsis_device_f4/src/system_stm32f4xx.c
# Unlike the F411 BSP (hand-rolled raw-register SPI/UART, written before the
# F4 LL tree was vendored), this BSP follows the F103 pattern and drives
# SPI/USART/GPIO through ST's LL drivers.
LL_SRC                := $(LL_DIR)/src/stm32f4xx_ll_gpio.c $(LL_DIR)/src/stm32f4xx_ll_spi.c \
                          $(LL_DIR)/src/stm32f4xx_ll_rcc.c $(LL_DIR)/src/stm32f4xx_ll_usart.c
# -------- TinyUSB (debug CDC port) --------
# This board has no SWD pads -- usb_cdc.c/usb_descriptors.c (device/config/
# string descriptors + OTG_FS bring-up) are our own glue around vendored
# TinyUSB device-mode core + CDC class + the DWC2 (OTG_FS) low-level driver,
# see third_party/tinyusb/LICENSE. tusb_config.h lives in $(BSP_DIR), already
# on the include path via -I$(BSP_DIR) below.
TINYUSB_DIR           := third_party/tinyusb/src
CFLAGS                += -I$(TINYUSB_DIR)
BSP_SRC               += $(BSP_DIR)/usb_cdc.c $(BSP_DIR)/usb_descriptors.c \
                          $(TINYUSB_DIR)/tusb.c $(TINYUSB_DIR)/common/tusb_fifo.c \
                          $(TINYUSB_DIR)/device/usbd.c $(TINYUSB_DIR)/device/usbd_control.c \
                          $(TINYUSB_DIR)/class/cdc/cdc_device.c \
                          $(TINYUSB_DIR)/portable/synopsys/dwc2/dcd_dwc2.c
else
$(error Unknown BOARD '$(BOARD)' -- expected stm32f103, stm32f103c8t6, stm32f411, or stm32f405)
endif

# -------- Real hardware clock bring-up --------
# HW=1 (default): compiles in $(BSP_DIR)/clock.c and runs real HSE+PLL
# bring-up before the scheduler starts ticking -- correct for real
# hardware, which is what the default BOARD (stm32f103c8t6) is.
#
# HW=0: boots on the reset-default HSI, no PLL. Forced regardless of any
# override when BOARD=stm32f103 (Renode-only) -- Renode's platform files
# don't model RCC, so an HSERDY/PLLRDY poll there spins forever. Not yet
# forced for stm32f411 -- no Renode platform file exists for it yet (see
# scripts/renode/), so this path is untested; the 16MHz figure is the F411's
# real HSI reset value, not yet reconciled against any simulator.
HW ?= 1
ifeq ($(BOARD),stm32f103)
override HW := 0
endif

ifeq ($(HW),1)
BSP_SRC += $(BSP_DIR)/clock.c
ifeq ($(BOARD),stm32f411)
CFLAGS  += -DOS_HW_CLOCK_INIT -DOS_CPU_HZ=100000000u
else ifeq ($(BOARD),stm32f405)
CFLAGS  += -DOS_HW_CLOCK_INIT -DOS_CPU_HZ=168000000u
else
CFLAGS  += -DOS_HW_CLOCK_INIT -DOS_CPU_HZ=72000000u
endif
else
# F4 parts (stm32f411, stm32f405) boot on the 16MHz HSI; see the stm32f411
# note above about this path being untested under any simulator.
ifneq (,$(filter $(BOARD),stm32f411 stm32f405))
CFLAGS  += -DOS_CPU_HZ=16000000u
else
CFLAGS  += -DOS_CPU_HZ=25000000u
endif
endif

# -------- Flags --------
# Overridable (make build OPT=-O1 ...): every timing number so far was
# measured at the -O0 default, so keep comparisons honest by stating OPT.
OPT     ?= -O0
CFLAGS  += -mcpu=$(CPU) -mthumb $(OPT) -g -ffreestanding -nostdlib -I. -I$(BSP_DIR)
# flight/ is the Simulink/MATLAB Coder generated flight controller
# (multirate: flightNav.c/.h is the nav half, rate_kernel.c/.h the fast
# PID half) plus its hand written C wrappers (flight_nav, flight_rate,
# flight_gyro, flight_codec, kernel_bridge). Both halves are in SRCS;
# only nav has a task calling it yet, so --gc-sections drops the rate/
# gyro half from the ELF until the rate task exists. Same bare include
# by path pattern as $(BSP_DIR) above.
CFLAGS  += -Iflight/include -Iflight/generated
# third_party/newlib_libm: this toolchain has no real libm, so flight/'s
# sin/cos/sqrt/etc calls are backed by vendored fdlibm/newlib source.
# Comes before any other -I that might provide a real math.h.
CFLAGS  += -Ithird_party/newlib_libm/include
# _IEEE_LIBM makes the asin/atan2/sqrt/pow wrapper files call
# __ieee754_x directly instead of needing nan()/finite()/errno.
# __OBSOLETE_MATH enables the simple classic e_pow.c implementation.
CFLAGS  += -D_IEEE_LIBM=1 -D__OBSOLETE_MATH=1
# This arm-none-eabi-gcc install has no libc at all (no newlib) -- only
# stdint.h/stdbool.h/stddef.h resolve, as GCC's own built-in freestanding
# headers. tinyusb/compat/ supplies the missing string.h/stdio.h/stdlib.h/
# inttypes.h (mostly empty stubs) plus real memcpy/memset/memmove/strlen
# bodies (tusb_libc.c, in SRCS below). Originally vendored for the F405's
# TinyUSB build, but the shared app/flight code (<string.h>, memset/strlen)
# needs it on every board, so it lives here rather than per-board.
CFLAGS  += -Ithird_party/tinyusb/compat
# $(BSP_DIR) above is what lets kernel/task.h and app.c #include "systick.h"/
# "imu.h"/etc. by bare name and have it resolve to the right board's BSP --
# same pattern spi.c already uses for CMSIS/LL headers (see CMSIS_DEV_DIR/
# LL_DIR below), not a new convention.
# -ffunction/-fdata-sections + --gc-sections let the linker drop individual
# unused functions, not just whole unused object files -- needed now that
# third_party/bmi270_sensor_api vendors far more than we actually call
# (FOC/OIS/tap/motion detection/... none of which we use).
CFLAGS  += -ffunction-sections -fdata-sections
LDFLAGS := -T $(LD_SCRIPT) -Wl,--gc-sections
# -nostdlib (above) also drops libgcc, the compiler's own runtime helpers --
# but the F4 LL USART driver's baud math does 64-bit division, which GCC
# emits as a call to libgcc's __aeabi_uldivmod rather than inline code.
# Linking libgcc back in is not linking a C library: it only provides these
# compiler-internal helpers, and --gc-sections keeps out anything unused.
LDFLAGS += -lgcc
# GDB-only debug helpers (spi_loopback_byte, uart_write_then_read_echo) are
# never called from firmware code, so --gc-sections drops them like any other
# dead code -- __attribute__((used)) alone doesn't survive section-level GC on
# this binutils, only compiler-level dead-code elim. -u forces the linker to
# keep each one as a GC root.
LDFLAGS += -Wl,-u,spi_loopback_byte -Wl,-u,uart_write_then_read_echo

# -------- CMSIS / ST LL I2C + SPI + USART drivers --------
# Vendored under third_party/ -- see each dir's LICENSE. Only the LL
# drivers are pulled in (not full HAL): they're register-level, have no
# HAL_Init or SysTick dependency, so they don't fight clock.c/kernel/tick.c.
# CMSIS_DIR (core_cmX.h, cmsis_gcc.h, ...) is shared across every board --
# CMSIS_DEV_DIR/LL_DIR/CHIP_CFLAGS/SYSTEM_SRC/LL_SRC are set per board above.
CMSIS_DIR := third_party/cmsis_core/include

CFLAGS += -I$(CMSIS_DIR) -I$(CMSIS_DEV_DIR) -I$(LL_DIR)/inc
CFLAGS += $(CHIP_CFLAGS) -DUSE_FULL_LL_DRIVER

BSP_SRC += $(LL_SRC)
BSP_SRC += $(SYSTEM_SRC)

# -------- MicoAir MTF-02P (UART, MSPv2 protocol) --------
# uart.c is USART1 + an ISR-fed ring buffer (see its own comment for why RX
# needs an interrupt here, unlike SPI/I2C). mspv2.c is a hand-written parser
# for the module's actual on-wire protocol, confirmed by capturing raw bytes
# and verifying frame format, CRC8-DVB-S2 checksums, and payload layout
# against INAV's own source (see mspv2.c's header comment). Both files are
# identical across bsp/stm32f103 and bsp/stm32f411 today -- $(BSP_DIR) picks
# the board-correct copy rather than hardcoding one.
BSP_SRC += $(BSP_DIR)/uart.c $(BSP_DIR)/mspv2.c

# -------- IMU (SPI) --------
# stm32f405 targets the BETAFPVF405 AIO FC, whose gyro is an ICM42688P/
# ICM42605 -- a different chip family from the BMI270 the other boards use,
# with no vendored sensor API (ST/InvenSense don't ship one the way Bosch
# does for the BMI270), so $(BSP_DIR)/imu.c there is a self-contained
# register-level driver and pulls in nothing extra.
ifeq ($(BOARD),stm32f405)
BSP_SRC += $(BSP_DIR)/spi.c $(BSP_DIR)/imu.c
# DSHOT600 motor output (onboard 4-in-1 ESC) -- see dshot.c/dshot.h for the
# pin/timer mapping and staged bring-up plan.
BSP_SRC += $(BSP_DIR)/dshot.c
else
# Bosch's official BMI270 Sensor API, vendored verbatim -- see
# third_party/bmi270_sensor_api/LICENSE. It owns the chip protocol (reset,
# DSP config upload, register map); $(BSP_DIR)/imu.c is just the SPI
# read/write/delay platform glue plus our ODR/range choices, and spi.c is
# hand-written (see its own comment).
BMI270_API_DIR := third_party/bmi270_sensor_api
CFLAGS += -I$(BMI270_API_DIR)/inc
BSP_SRC += $(BSP_DIR)/spi.c $(BSP_DIR)/imu.c $(BMI270_API_DIR)/src/bmi2.c $(BMI270_API_DIR)/src/bmi270.c
endif

# -------- Sources (edit to match your tree) --------
SRCS := \
	arch/arm_cm/startup.c \
	arch/arm_cm/port.c \
	arch/arm_cm/crash_dump.c \
	kernel/main.c \
	kernel/rtt.c \
	kernel/rtt_print.c \
	$(APP_SRC) \
	app/imu_task.c \
	app/imu_state.c \
	app/nav_result_state.c \
	app/rate_demand_state.c \
	app/tof_flow_task.c \
	app/range_flow_state.c \
	app/cpu_stats_task.c \
	app/debug_print.c \
	third_party/tinyusb/compat/tusb_libc.c \
	app/flight_task.c \
	flight/generated/flightNav.c \
	flight/generated/rate_kernel.c \
	flight/src/flight_codec.c \
	flight/src/flight_nav.c \
	flight/src/flight_rate.c \
	flight/src/flight_gyro.c \
	flight/src/kernel_bridge.c \
	third_party/newlib_libm/src/s_fabs.c \
	third_party/newlib_libm/src/s_floor.c \
	third_party/newlib_libm/src/s_atan.c \
	third_party/newlib_libm/src/e_atan2.c \
	third_party/newlib_libm/src/e_sqrt.c \
	third_party/newlib_libm/src/e_asin.c \
	third_party/newlib_libm/src/s_sin.c \
	third_party/newlib_libm/src/s_cos.c \
	third_party/newlib_libm/src/k_sin.c \
	third_party/newlib_libm/src/k_cos.c \
	third_party/newlib_libm/src/e_rem_pio2.c \
	third_party/newlib_libm/src/k_rem_pio2.c \
	third_party/newlib_libm/src/e_pow.c \
	third_party/newlib_libm/src/math_err.c \
	third_party/newlib_libm/src/s_scalbn.c \
	third_party/newlib_libm/src/s_copysign.c \
	third_party/newlib_libm/src/w_asin.c \
	third_party/newlib_libm/src/w_atan2.c \
	third_party/newlib_libm/src/w_sqrt.c \
	third_party/newlib_libm/src/w_pow.c \
	third_party/newlib_libm/src/sf_fabs.c \
	third_party/newlib_libm/src/sf_floor.c \
	third_party/newlib_libm/src/sf_sin.c \
	third_party/newlib_libm/src/sf_cos.c \
	third_party/newlib_libm/src/kf_sin.c \
	third_party/newlib_libm/src/kf_cos.c \
	third_party/newlib_libm/src/ef_rem_pio2.c \
	third_party/newlib_libm/src/kf_rem_pio2.c \
	third_party/newlib_libm/src/sf_scalbn.c \
	third_party/newlib_libm/src/sf_copysign.c \
	third_party/newlib_libm/src/sf_fmin.c \
	third_party/newlib_libm/src/sf_fmax.c \
	third_party/newlib_libm/src/sf_fpclassify.c \
	third_party/newlib_libm/src/errno_shim.c \
	benchmark/bench_clock.c \
	kernel/tick.c \
	kernel/clock_us.c \
	kernel/task.c \
	kernel/scheduler.c \
	kernel/memory.c \
	kernel/mutex.c \
	kernel/semaphore.c \
	kernel/mempool.c \
	kernel/queue.c \
	kernel/lfqueue.c \
	kernel/kalloc.c \
	$(BSP_SRC)

OBJS := $(SRCS:%.c=$(BUILD_DIR)/%.o)

.PHONY: build check-board bench-sched renode renode-debug debug sections segments symbols disasm clean

# ---------- Build ----------
BOARD_MARKER := $(BUILD_DIR)/.board_marker
BUILD_ID := $(BOARD)|$(APP_SRC)|$(HW)|$(OPT)

check-board:
	mkdir -p $(BUILD_DIR)
	if [ -f $(BOARD_MARKER) ] && [ "$$(cat $(BOARD_MARKER))" != "$(BUILD_ID)" ]; then \
		echo "Board/app changed ($$(cat $(BOARD_MARKER)) -> $(BUILD_ID)) -- cleaning stale build"; \
		rm -rf $(BUILD_DIR); \
		mkdir -p $(BUILD_DIR); \
	fi
	echo "$(BUILD_ID)" > $(BOARD_MARKER)

build: check-board $(ELF)

# Context-switch benchmark: same kernel/BSP, app swapped for the os_yield
# ping-pong in benchmark/bench_yield_app.c (BOARD/HW overrides pass through).
# check-board sees the APP_SRC change and cleans the stale build automatically.
bench-sched:
	$(MAKE) build APP_SRC=benchmark/bench_yield_app.c

$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) $(LD_SCRIPT)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(OBJS) $(LDFLAGS) -o $@

# ---------- Run / Debug ----------
renode: build
	$(RENODE) --disable-gui $(RENODE_RUN_SCRIPT)

# GDB port must match `machine StartGdbServer` in $(RENODE_DEBUG_SCRIPT).
RENODE_GDB_PORT := 3333
RENODE_LOG      := $(BUILD_DIR)/renode.log

# Starts Renode in the background (log at $(RENODE_LOG)), waits for its GDB
# server to come up, attaches gdb, then kills Renode when gdb exits. 
renode-debug:
	if [ ! -f $(ELF) ]; then \
		echo "$(ELF) not found -- run 'make build' first" >&2; \
		exit 1; \
	fi; \
	if lsof -nP -iTCP:$(RENODE_GDB_PORT) -sTCP:LISTEN >/dev/null 2>&1; then \
		echo "Port $(RENODE_GDB_PORT) is already in use -- killing existing Renode session" >&2; \
		kill $$(lsof -nP -tiTCP:$(RENODE_GDB_PORT) -sTCP:LISTEN) 2>/dev/null; \
		while lsof -nP -iTCP:$(RENODE_GDB_PORT) -sTCP:LISTEN >/dev/null 2>&1; do sleep 0.2; done; \
	fi; \
	$(RENODE) --disable-gui $(RENODE_DEBUG_SCRIPT) > $(RENODE_LOG) 2>&1 & \
	RENODE_PID=$$!; \
	trap "kill $$RENODE_PID 2>/dev/null" EXIT INT TERM; \
	until lsof -nP -iTCP:$(RENODE_GDB_PORT) -sTCP:LISTEN >/dev/null 2>&1; do \
		if ! kill -0 $$RENODE_PID 2>/dev/null; then \
			echo "Renode exited early; see $(RENODE_LOG)" >&2; \
			exit 1; \
		fi; \
		sleep 0.2; \
	done; \
	$(GDB) $(ELF) -ex "target remote 127.0.0.1:$(RENODE_GDB_PORT)"; \
	kill $$RENODE_PID 2>/dev/null

debug: build
	$(GDB) $(ELF)

# ---------- Inspection ----------
sections: build
	$(READELF) -S $(ELF)

segments: build
	$(READELF) -l $(ELF)

symbols: build
	$(NM) $(ELF)

disasm: build
	$(OBJDUMP) -d $(ELF)

# ---------- Host-side flight library tests ----------
# The multirate branch's own harness, run against THIS tree's vendored
# copy (the whole point: upstream validated its copy, not ours, and ours
# carries the F411 gyro retune in flight/src/flight_gyro.c).
# test_scheduler.c / verify_fast.py / fast_reference.csv are byte-copies
# from the quadcopter repo (no gyro-filter involvement, so they run
# unmodified); test_rate_f411.c / test_hover_f411.c are bench-cadence
# adaptations -- see their headers for exactly what changed and why.
# replay.py is NOT runnable here: its fixtures live in the quadcopter
# workspace's ../integration/results, which isn't vendored.
HOSTCC ?= cc
FLIGHT_HOST_CFLAGS_BASE := -std=c11 -ffp-contract=off -Iflight/include -Iflight/generated
FLIGHT_HOST_CFLAGS := $(FLIGHT_HOST_CFLAGS_BASE) -O2
FLIGHT_HOST_SRCS := flight/src/flight_rate.c flight/src/flight_gyro.c \
	flight/src/flight_nav.c flight/src/flight_codec.c \
	flight/src/kernel_bridge.c flight/generated/flightNav.c \
	flight/generated/rate_kernel.c

# Two gyro variants: upstream tests (test_rate.c/test_hover.c, also
# byte-copies) compile the default 8kHz filter -- the F405 configuration,
# both PID profiles; the f411 variants compile the FLIGHT_GYRO_FS_3200
# retune the F411 build actually flies.
.PHONY: flight-host-tests
flight-host-tests:
	mkdir -p $(BUILD_DIR)/host
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) $(FLIGHT_HOST_SRCS) flight/tests/test_scheduler.c -lm -o $(BUILD_DIR)/host/test_scheduler
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) $(FLIGHT_HOST_SRCS) flight/tests/test_handoff.c -lm -o $(BUILD_DIR)/host/test_handoff
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) $(FLIGHT_HOST_SRCS) app/nav_result_state.c app/rate_demand_state.c flight/tests/host_os_stub.c flight/tests/test_mailboxes.c -lm -o $(BUILD_DIR)/host/test_mailboxes
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) $(FLIGHT_HOST_SRCS) flight/tests/test_rate.c -lm -o $(BUILD_DIR)/host/test_rate
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) $(FLIGHT_HOST_SRCS) flight/tests/test_hover.c -lm -o $(BUILD_DIR)/host/test_hover
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) -DFLIGHT_GYRO_FS_3200 $(FLIGHT_HOST_SRCS) flight/tests/test_rate_f411.c -lm -o $(BUILD_DIR)/host/test_rate_f411
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) -DFLIGHT_GYRO_FS_3200 $(FLIGHT_HOST_SRCS) flight/tests/test_hover_f411.c -lm -o $(BUILD_DIR)/host/test_hover_f411
	$(HOSTCC) $(FLIGHT_HOST_CFLAGS) -shared -fPIC flight/generated/rate_kernel.c flight/src/kernel_bridge.c -o $(BUILD_DIR)/host/replay.dylib
	$(BUILD_DIR)/host/test_scheduler
	$(BUILD_DIR)/host/test_handoff
	$(BUILD_DIR)/host/test_mailboxes
	$(BUILD_DIR)/host/test_rate
	$(BUILD_DIR)/host/test_hover
	$(BUILD_DIR)/host/test_rate_f411
	$(BUILD_DIR)/host/test_hover_f411
	python3 flight/tests/verify_fast.py $(BUILD_DIR)/host/replay.dylib

# ---------- Hardened host tests: UBSan x {-O0, -O2} ----------
# The same flight sources and suites as flight-host-tests, compiled with
# UBSan and run at BOTH optimization extremes. This is the cheap detector
# for the main -O2 risk on the target: latent undefined behavior that
# only changes codegen when the optimizer gets aggressive. A UB hit
# aborts the run here, on the host, in seconds -- instead of surfacing as
# a silent flight-code miscompile on the board. The MATLAB parity check
# (verify_fast.py) also runs against an -O0 and an -O2 replay dylib to
# pin numerics as optimization-insensitive.
#
# ASan is deliberately NOT included: on this machine (Darwin 27 + current
# CLT) any -fsanitize=address binary -- even int main(){return 0;} --
# hangs forever in dyld's initializer scan before main. Verified Nov 2026;
# retry after the next Xcode CLT update. UBSan (incl. array bounds) is
# the half that targets the optimizer-risk class anyway.
FLIGHT_SAN_FLAGS := -fsanitize=undefined,float-divide-by-zero,local-bounds -fno-sanitize-recover=all -fno-omit-frame-pointer -g
FLIGHT_SAN_SUITES := test_scheduler test_handoff test_rate test_hover
FLIGHT_SAN_SUITES_F411 := test_rate_f411 test_hover_f411

.PHONY: flight-host-tests-hardened
flight-host-tests-hardened:
	mkdir -p $(BUILD_DIR)/host
	set -e; for opt in -O0 -O2; do \
		echo "=== sanitized $$opt ==="; \
		for t in $(FLIGHT_SAN_SUITES); do \
			$(HOSTCC) $(FLIGHT_HOST_CFLAGS_BASE) $$opt $(FLIGHT_SAN_FLAGS) $(FLIGHT_HOST_SRCS) flight/tests/$$t.c -lm -o $(BUILD_DIR)/host/$$t.san; \
			$(BUILD_DIR)/host/$$t.san; \
		done; \
		for t in $(FLIGHT_SAN_SUITES_F411); do \
			$(HOSTCC) $(FLIGHT_HOST_CFLAGS_BASE) $$opt -DFLIGHT_GYRO_FS_3200 $(FLIGHT_SAN_FLAGS) $(FLIGHT_HOST_SRCS) flight/tests/$$t.c -lm -o $(BUILD_DIR)/host/$$t.san; \
			$(BUILD_DIR)/host/$$t.san; \
		done; \
		$(HOSTCC) $(FLIGHT_HOST_CFLAGS_BASE) $$opt $(FLIGHT_SAN_FLAGS) $(FLIGHT_HOST_SRCS) app/nav_result_state.c app/rate_demand_state.c flight/tests/host_os_stub.c flight/tests/test_mailboxes.c -lm -o $(BUILD_DIR)/host/test_mailboxes.san; \
		$(BUILD_DIR)/host/test_mailboxes.san; \
	done
	set -e; for opt in -O0 -O2; do \
		$(HOSTCC) $(FLIGHT_HOST_CFLAGS_BASE) $$opt -shared -fPIC flight/generated/rate_kernel.c flight/src/kernel_bridge.c -o $(BUILD_DIR)/host/replay$$opt.dylib; \
		python3 flight/tests/verify_fast.py $(BUILD_DIR)/host/replay$$opt.dylib; \
	done
	@echo "hardened host tests: all suites clean under UBSan at -O0 and -O2"

# ---------- Cleanup ----------
clean:
	rm -rf $(BUILD_DIR)

flash:
	STM32_Programmer_CLI -c port=SWD -w build/rtos.elf -rst

# Commands for interacting with board from remote Raspberry Pi

.PHONY: check-pi
check-pi:
	@test -f build/rtos.elf || { echo "build/rtos.elf not found, run 'make' first"; exit 1; }
	@nc -z localhost 3333 || { echo "Nothing on localhost:3333, start the tunnel: ssh -N debugpi"; exit 1; }

.PHONY: flash-pi
flash-pi: check-pi
	@ls -l build/rtos.elf
	arm-none-eabi-gdb -batch build/rtos.elf \
		-ex "target extended-remote localhost:3333" \
		-ex "monitor reset halt" \
		-ex "load" \
		-ex "monitor reset run" \
		-ex "detach"

.PHONY: debug-pi
debug-pi: check-pi
	arm-none-eabi-gdb build/rtos.elf -ex "target extended-remote localhost:3333" -ex "monitor reset halt"

# openocd.service on the pi runs with RTT always enabled (see
# scripts/openocd/stm32f103c8t6_rtt.cfg), listening on port 9090.
.PHONY: view-rtt
view-rtt:
	ssh -o ClearAllForwardings=yes debugpi "echo -e 'rtt stop\rrtt start\r' | nc -q1 localhost 4444"
	@nc -z localhost 9090 || { echo "Nothing on localhost:9090, check OpenOCD is running the RTT cfg on the pi and the tunnel forwards port 9090"; exit 1; }
	nc localhost 9090

# OpenOCD's background RTT poller and an active debug-pi session can race
# over the SWD adapter and wedge the RTT bridge (connections on 9090
# accepted then dropped with zero bytes) -- this flushes it via OpenOCD's
# telnet console. ClearAllForwardings avoids clashing with an already-open
# `ssh -N debugpi` tunnel holding the same LocalForward ports.
.PHONY: restart-rtt-pi
restart-rtt-pi:
	ssh -o ClearAllForwardings=yes debugpi "echo -e 'rtt stop\rrtt start\r' | nc -q1 localhost 4444"


