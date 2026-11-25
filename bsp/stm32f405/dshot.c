// DSHOT150 motor output (switched down from DSHOT600 -- see dshot.h and
// the bring-up history for why: every real frame, at every value tried,
// produced zero response, while the "beep" we initially thought confirmed
// DSHOT600 working turned out to just be the ESC's own automatic
// power-on chime, unrelated to any command. This board's Betaflight
// *target* defaults to DSHOT600, but the ESC's actual configured protocol
// speed lives in its own separate flash, untouched by anything we flash
// to the FC -- if it's still set to a slower speed from however it was
// last configured, DSHOT600's pulses would be too fast/narrow for it to
// sample correctly, failing every frame's CRC silently. DSHOT150 is the
// slowest standard speed, most likely to land inside whatever the ESC
// actually expects if a protocol-speed mismatch is the real problem.
//
// Pin/timer mapping confirmed against the real BETAFPVF405 Betaflight
// target (`resource MOTOR n <pin>` + `timer <pin> AFn`) and cross-checked
// against the STM32F405 datasheet's own alternate-function table (Table 9):
//   Motor 1 -> PB0 (AF2) -> TIM3_CH3
//   Motor 2 -> PB1 (AF2) -> TIM3_CH4
//   Motor 3 -> PA3 (AF1) -> TIM2_CH4
//   Motor 4 -> PA2 (AF1) -> TIM2_CH3
// DMA1 request mapping confirmed against RM0090 Table 42:
//   TIM2_UP -> DMA1 Stream1, Channel3
//   TIM3_UP -> DMA1 Stream2, Channel5
// No LL timer or DMA driver is vendored for F4 in this tree
// (third_party/stm32f4xx_ll only has bus/gpio/i2c/rcc/spi/usart) --
// hand-rolled register access via the real CMSIS structs throughout, same
// pattern as spi.c's hand-rolled DMA code.
#include "dshot.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include <stddef.h>
#include <stdint.h>

// Timer clock derivation: APB1 prescaler is /4 here (see clock.c), and on
// every STM32F4 part, when an APBx prescaler != 1 the corresponding timers
// run at 2x the peripheral bus clock, not the bus clock itself (RM0090
// 6.2, "Clocks"). So TIM2/TIM3 (both APB1 timers) count at
// 2 * (168MHz / 4) = 84MHz, not 42MHz.
#define TIMER_CLOCK_HZ 84000000u

// DSHOT150 bit rate = 150kHz exactly (confirmed against the published
// DSHOT timing table: 6.67us bit period). 84MHz / 150kHz = 560
// ticks/period exactly, no rounding needed for the period itself.
#define BIT_PERIOD_TICKS 560u
#define PWM_MODE1 6u // OCxM = 110: PWM mode 1 (high while CNT < CCRx)

// T1H/T0H are 14/20 and 7/20 of the bit period (70%/35%) -- cross-checked
// directly against Betaflight's actual driver (dshot_dpwm.h: MOTOR_BIT_1=14,
// MOTOR_BIT_0=7, MOTOR_BITLENGTH=20, used verbatim at every DSHOT speed).
// An earlier version of this file used 75%/37.5%, misremembered from a
// timing table rather than checked against a real implementation -- wrong,
// though probably not the main reason nothing responded, since any
// reasonable receiver's decode threshold sits well clear of both ratios.
// 560/20=28 exactly, so 28*7=196 and 28*14=392 -- still no rounding error.
#define CCR_BIT1 392u
#define CCR_BIT0 196u
#define CCR_IDLE 0u // true 0%% duty -- a flat LOW line, NOT the same as a '0' bit's 35%% pulse

// Found via the stage_m7 pin-probe diagnostic: without this padding, the
// timer just keeps repeating whatever CCR value the frame's last bit left
// it at, forever, until the next send -- there's no actual LOW gap between
// frames, just one unbroken, unsynchronized pulse train. A real DSHOT
// receiver needs a clean idle gap to find frame boundaries, so every send
// appends a few true-zero-duty periods after the 16 real bits to force the
// line flat LOW once the frame ends, instead of parking on the last bit.
#define DSHOT_FRAME_BITS 16u
#define IDLE_PAD_BITS 2u
#define DSHOT_BUF_BITS (DSHOT_FRAME_BITS + IDLE_PAD_BITS)
#define BURST_WORDS (DSHOT_BUF_BITS * 2u) // 2 channels (CCR3+CCR4) per timer per bit

// DMA1 Stream1/Stream2 DBA (DMA Base Address, in 32-bit-word units from the
// timer's own base address) -- computed from the real CMSIS TIM_TypeDef
// layout: CCR3 sits at byte offset 0x3C (word index 15, counting CR1 as
// word 0). DBL=1 means "2 registers per burst" (CCR3, then CCR4).
#define TIM_DCR_CCR3_BURST2 ((15u << TIM_DCR_DBA_Pos) | (1u << TIM_DCR_DBL_Pos))

static uint32_t g_tim2_buf[BURST_WORDS]; // CH3=Motor4, CH4=Motor3
static uint32_t g_tim3_buf[BURST_WORDS]; // CH3=Motor1, CH4=Motor2
static uint16_t g_motor_value[4];        // indexed by dshot_motor_t, 0 = disarm

static void setup_timer(TIM_TypeDef *tim)
{
    tim->PSC = 0u;
    tim->ARR = BIT_PERIOD_TICKS - 1u;

    tim->CCMR2 = (PWM_MODE1 << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE
               | (PWM_MODE1 << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;
    tim->CCR3 = CCR_BIT0; // idle-safe starting value; dshot_send_all() overwrites per-frame
    tim->CCR4 = CCR_BIT0;
    tim->CCER = TIM_CCER_CC3E | TIM_CCER_CC4E;

    tim->DCR = TIM_DCR_CCR3_BURST2;

    tim->CR1 = TIM_CR1_ARPE;
    tim->EGR = TIM_EGR_UG; // forces PSC/ARR/CCR preloaded values to latch immediately
    tim->CR1 |= TIM_CR1_CEN;
}

void dshot_init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA1);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);

    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_0, LL_GPIO_MODE_ALTERNATE); // Motor 1
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_1, LL_GPIO_MODE_ALTERNATE); // Motor 2
    LL_GPIO_SetAFPin_0_7(GPIOB, LL_GPIO_PIN_0, LL_GPIO_AF_2);
    LL_GPIO_SetAFPin_0_7(GPIOB, LL_GPIO_PIN_1, LL_GPIO_AF_2);
    LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_0, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_1, LL_GPIO_SPEED_FREQ_VERY_HIGH);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_ALTERNATE); // Motor 4
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_3, LL_GPIO_MODE_ALTERNATE); // Motor 3
    LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_2, LL_GPIO_AF_1);
    LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_3, LL_GPIO_AF_1);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_2, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_3, LL_GPIO_SPEED_FREQ_VERY_HIGH);

    setup_timer(TIM3); // CH3=Motor1 (PB0), CH4=Motor2 (PB1)
    setup_timer(TIM2); // CH3=Motor4 (PA2), CH4=Motor3 (PA3)

    for (uint32_t i = 0; i < 4u; i++) {
        g_motor_value[i] = 0u; // disarm
    }
}

void dshot_set_throttle(dshot_motor_t motor, uint16_t value)
{
    if ((uint32_t)motor < 4u) {
        g_motor_value[motor] = value & 0x07FFu; // DSHOT value is 11 bits
    }
}

// value11<<1 | telemetry forms the 12-bit payload; CRC is the XOR of its
// three nibbles, masked to 4 bits -- confirmed against two independent
// DSHOT references, not guessed (this exact formula is what every real
// DSHOT implementation uses).
static uint16_t build_frame(uint16_t value11, int telemetry)
{
    uint16_t data12 = (uint16_t)((value11 << 1) | (telemetry ? 1u : 0u));
    uint16_t crc = (uint16_t)((data12 ^ (data12 >> 4) ^ (data12 >> 8)) & 0x0Fu);

    return (uint16_t)((data12 << 4) | crc);
}

// Expands a 16-bit DSHOT frame into burst-buffer CCR values for one
// channel pair, MSB-first (bit 15 -- the first throttle bit -- is sent
// first, matching the frame layout in dshot.h's comment).
static void fill_burst_buffer(uint32_t *buf, uint16_t frame_ch3, uint16_t frame_ch4)
{
    for (uint32_t i = 0; i < DSHOT_FRAME_BITS; i++) {
        uint32_t bit_index = DSHOT_FRAME_BITS - 1u - i;
        uint32_t bit_ch3 = (frame_ch3 >> bit_index) & 1u;
        uint32_t bit_ch4 = (frame_ch4 >> bit_index) & 1u;

        buf[2u * i]      = bit_ch3 ? CCR_BIT1 : CCR_BIT0;
        buf[2u * i + 1u] = bit_ch4 ? CCR_BIT1 : CCR_BIT0;
    }

    for (uint32_t i = DSHOT_FRAME_BITS; i < DSHOT_BUF_BITS; i++) {
        buf[2u * i]      = CCR_IDLE;
        buf[2u * i + 1u] = CCR_IDLE;
    }
}

// Fire-and-forget: doesn't wait for the previous burst to finish before
// overwriting its buffer. Safe in practice because a full burst (18 bit
// periods including idle padding, 6.67us each at DSHOT150) takes ~120us
// and this is never called faster than every few milliseconds -- if that
// ever changes, this needs a completion interrupt (same semaphore pattern
// as spi1_transfer_dma()) before it's safe to call back-to-back.
static void dma_burst_send(DMA_Stream_TypeDef *stream, uint32_t chsel, TIM_TypeDef *tim, const uint32_t *buf)
{
    stream->CR &= ~DMA_SxCR_EN;
    while (stream->CR & DMA_SxCR_EN) {}

    // Leftover TC/TE/DME/FE flags from the previous burst must be cleared
    // before re-arming -- found via register readback (stage_m6 diagnostic)
    // that without this, the stream eventually stops actually transferring
    // on repeated calls (EN clears itself, NDTR never leaves 32 -- never
    // even starts), which is why every prior DSHOT test went silent after
    // running for a while regardless of protocol speed or value sent.
    // Streams 0-3 flags live in LIFCR; DMA1_Stream1/2 are both low streams.
    DMA1->LIFCR = 0x0FFFFFFFu;

    stream->PAR  = (uint32_t)(uintptr_t)&tim->DMAR;
    stream->M0AR = (uint32_t)(uintptr_t)buf;
    stream->NDTR = BURST_WORDS;
    stream->CR   = chsel | DMA_SxCR_MINC
                 | (2u << DMA_SxCR_PSIZE_Pos) | (2u << DMA_SxCR_MSIZE_Pos) // 32-bit peripheral/memory size, matching CCRx's register width
                 | DMA_SxCR_DIR_0; // memory-to-peripheral

    stream->CR |= DMA_SxCR_EN;
    tim->DIER |= TIM_DIER_UDE; // enable the timer's update-event DMA request
}

void dshot_send_all(void)
{
    uint16_t frame_m1 = build_frame(g_motor_value[DSHOT_MOTOR_1], 0);
    uint16_t frame_m2 = build_frame(g_motor_value[DSHOT_MOTOR_2], 0);
    uint16_t frame_m3 = build_frame(g_motor_value[DSHOT_MOTOR_3], 0);
    uint16_t frame_m4 = build_frame(g_motor_value[DSHOT_MOTOR_4], 0);

    fill_burst_buffer(g_tim3_buf, frame_m1, frame_m2); // CH3=M1, CH4=M2
    fill_burst_buffer(g_tim2_buf, frame_m4, frame_m3); // CH3=M4, CH4=M3

    dma_burst_send(DMA1_Stream2, DMA_SxCR_CHSEL_0 | DMA_SxCR_CHSEL_2, TIM3, g_tim3_buf); // channel 5 = 0b101
    dma_burst_send(DMA1_Stream1, DMA_SxCR_CHSEL_0 | DMA_SxCR_CHSEL_1, TIM2, g_tim2_buf); // channel 3 = 0b011
}
