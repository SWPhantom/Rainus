// Testus: play a configurable sequence of dry-contact simulations for Rainus.
#include "ch32fun.h"
#include <stdint.h>
#include <stddef.h>

// ---- Test configuration --------------------------------------------------
// These are Testus pins. Connect each to the named Rainus input, plus GND.
#define TIP_OUTPUT_PIN   PA10  // Rainus A0
#define FLUSH_OUTPUT_PIN PA12  // Rainus A2; shared with Testus USB2 data.

#define PULSE_MS          100u
#define START_DELAY_MS  10000u
#define START_FLUSH_COUNT   5u
#define START_FLUSH_GAP_MS 2000u
#define FINAL_FLUSH_ENABLED 1
#define FINAL_FLUSH_DELAY_MS 2000u

// The deploy script can override this without editing the pattern.
#ifndef TESTUS_REPEATS
#define TESTUS_REPEATS 5760u
#endif

typedef enum { TIP, FLUSH } signal_t;
typedef struct {
    uint32_t delay_ms; // Delay from the preceding pulse's falling edge.
    signal_t signal;
} pattern_entry_t;

static const pattern_entry_t pattern[] = {
    { 5000u, TIP },
    // Example: { 2000u, FLUSH },
};
// ---- End test configuration ----------------------------------------------

#define LED_PIN PA15
#define LED_ON_MS 50u
#define LED_OFF_MS 50u
#define DONE_PERIOD_MS 5000u

_Static_assert(TIP_OUTPUT_PIN != FLUSH_OUTPUT_PIN, "Output pins must differ");
_Static_assert(TIP_OUTPUT_PIN != LED_PIN && FLUSH_OUTPUT_PIN != LED_PIN,
               "An output cannot use the LED pin");
_Static_assert(PULSE_MS > 0 && PULSE_MS <= START_FLUSH_GAP_MS,
               "Invalid startup pulse length or gap");
_Static_assert(!FINAL_FLUSH_ENABLED || PULSE_MS <= FINAL_FLUSH_DELAY_MS,
               "Final delay must accommodate the previous pulse");
_Static_assert(TESTUS_REPEATS > 0, "TESTUS_REPEATS must be positive");

#ifdef TESTUS_HOST_TEST
extern uint32_t testus_mock_now_ms(void);
static uint32_t now_ms(void) { return testus_mock_now_ms(); }
#else
// Extend the low 32 bits of SysTick into milliseconds. Polling happens many
// times per second, well within one low-counter wrap even during long waits.
static uint32_t now_ms(void)
{
    static uint32_t last_ticks, remainder, milliseconds;
    uint32_t ticks = (uint32_t)SysTick->CNT;
    uint32_t elapsed = ticks - last_ticks;
    last_ticks = ticks;
    milliseconds += elapsed / DELAY_MS_TIME;
    remainder += elapsed % DELAY_MS_TIME;
    if (remainder >= DELAY_MS_TIME) {
        remainder -= DELAY_MS_TIME;
        ++milliseconds;
    }
    return milliseconds;
}
#endif

// Activity indications are queued and updated during waits, never using a
// blocking LED delay in the pulse schedule. The board's blue LED is active low.
static uint32_t led_pending, led_changed_at;
static int led_lit;

static void led_update(uint32_t now)
{
    if (led_lit && (uint32_t)(now - led_changed_at) >= LED_ON_MS) {
        funDigitalWrite(LED_PIN, FUN_HIGH);
        led_lit = 0;
        led_changed_at = now;
    } else if (!led_lit && led_pending &&
               (uint32_t)(now - led_changed_at) >= LED_OFF_MS) {
        funDigitalWrite(LED_PIN, FUN_LOW);
        led_lit = 1;
        --led_pending;
        led_changed_at = now;
    }
}

static void wait_since(uint32_t start, uint32_t duration)
{
    uint32_t now;
    do {
        now = now_ms();
        led_update(now);
    } while ((uint32_t)(now - start) < duration);
}

static uint32_t pulse(signal_t signal)
{
    uint32_t pin = signal == TIP ? TIP_OUTPUT_PIN : FLUSH_OUTPUT_PIN;
    uint32_t start = now_ms();
    funDigitalWrite(pin, FUN_LOW); // Open-drain: pull down, never drive high.
    led_pending += signal == TIP ? 1u : 2u;
    wait_since(start, PULSE_MS);
    funDigitalWrite(pin, FUN_HIGH); // Open-drain HIGH releases the input.
    return start;
}

static int valid_pattern(void)
{
    for (size_t i = 0; i < sizeof(pattern) / sizeof(pattern[0]); ++i) {
        if (pattern[i].delay_ms < PULSE_MS ||
            (pattern[i].signal != TIP && pattern[i].signal != FLUSH)) return 0;
    }
    return 1;
}

static void run_sequence(uint32_t startup_at, const pattern_entry_t *entries,
                         size_t entry_count, uint32_t repeats)
{
    uint32_t previous = startup_at;
    wait_since(previous, START_DELAY_MS);
    for (uint32_t i = 0; i < START_FLUSH_COUNT; ++i) {
        if (i != 0) wait_since(previous, START_FLUSH_GAP_MS);
        previous = pulse(FLUSH);
    }
    // With no startup markers, measure the first delay from startup completion.
    if (START_FLUSH_COUNT == 0) previous = now_ms();
    for (uint32_t loop = 0; loop < repeats; ++loop) {
        for (size_t i = 0; i < entry_count; ++i) {
            wait_since(previous, entries[i].delay_ms);
            previous = pulse(entries[i].signal);
        }
    }
    if (FINAL_FLUSH_ENABLED) {
        wait_since(previous, FINAL_FLUSH_DELAY_MS);
        (void)pulse(FLUSH);
    }
}

#ifndef TESTUS_HOST_TEST
int main(void)
{
    SystemInit();
    funGpioInitAll();
    // Release debug pin overrides, allowing configurable debug-capable pins.
    AFIO->PCFR1 = (AFIO->PCFR1 & ~AFIO_PCFR1_SWJ_CFG) | AFIO_PCFR1_SWJ_CFG_DISABLE;

    // Set output latches to released before enabling open-drain mode.
    funDigitalWrite(TIP_OUTPUT_PIN, FUN_HIGH);
    funDigitalWrite(FLUSH_OUTPUT_PIN, FUN_HIGH);
    funPinMode(TIP_OUTPUT_PIN, GPIO_CFGLR_OUT_2Mhz_OD);
    funPinMode(FLUSH_OUTPUT_PIN, GPIO_CFGLR_OUT_2Mhz_OD);
    funDigitalWrite(LED_PIN, FUN_HIGH);
    funPinMode(LED_PIN, GPIO_CFGLR_OUT_2Mhz_PP);

    // Count the startup flashes as part of the delay before the first pulse.
    uint32_t startup_at = now_ms();
    for (int i = 0; i < 2; ++i) {
        funDigitalWrite(LED_PIN, FUN_LOW);
        Delay_Ms(250);
        funDigitalWrite(LED_PIN, FUN_HIGH);
        Delay_Ms(250);
    }

    // Invalid configuration: continuous rapid flashing, with outputs released.
    if (!valid_pattern()) {
        for (;;) {
            funDigitalWrite(LED_PIN, FUN_LOW);
            Delay_Ms(100);
            funDigitalWrite(LED_PIN, FUN_HIGH);
            Delay_Ms(100);
        }
    }

    run_sequence(startup_at, pattern, sizeof(pattern) / sizeof(pattern[0]), TESTUS_REPEATS);
    // Finish the final activity indication before starting completion flashes.
    while (led_pending || led_lit) led_update(now_ms());
    funDigitalWrite(LED_PIN, FUN_HIGH);
    for (;;) {
        uint32_t start = now_ms();
        for (int i = 0; i < 3; ++i) {
            funDigitalWrite(LED_PIN, FUN_LOW);
            Delay_Ms(LED_ON_MS);
            funDigitalWrite(LED_PIN, FUN_HIGH);
            Delay_Ms(LED_OFF_MS);
        }
        wait_since(start, DONE_PERIOD_MS);
    }
}
#endif
