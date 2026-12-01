#define TESTUS_HOST_TEST 1
#include "../testus.c"
#include <assert.h>
#include <stdio.h>

typedef struct { uint32_t time, pin; } edge_t;
static edge_t edges[TESTUS_REPEATS + START_FLUSH_COUNT + 10];
static size_t edge_count;
static uint32_t simulated_ms;
static int pulse_active;
static uint32_t pulse_pin, pulse_time;

uint32_t testus_mock_now_ms(void) { return ++simulated_ms; }

void testus_mock_write(uint32_t pin, int value)
{
    if (pin != LED_PIN && value == FUN_LOW) {
        assert(!pulse_active);
        pulse_active = 1;
        pulse_pin = pin;
        pulse_time = simulated_ms;
        assert(edge_count < sizeof(edges) / sizeof(edges[0]));
        edges[edge_count++] = (edge_t){ simulated_ms, pin };
    } else if (pin != LED_PIN && value == FUN_HIGH) {
        assert(pulse_active && pin == pulse_pin);
        assert(simulated_ms - pulse_time >= PULSE_MS);
        assert(simulated_ms - pulse_time <= PULSE_MS + 1);
        pulse_active = 0;
    }
}

static void check_gap(uint32_t earlier, uint32_t later, uint32_t expected)
{
    // The host clock advances 1 ms per clock read, including call overhead.
    assert(later - earlier >= expected && later - earlier <= expected + 2);
}

int main(void)
{
    assert(valid_pattern());
    uint32_t startup_at = testus_mock_now_ms();
    run_sequence(startup_at, pattern, sizeof(pattern) / sizeof(pattern[0]), TESTUS_REPEATS);
    assert(!pulse_active);
    assert(edge_count == START_FLUSH_COUNT + TESTUS_REPEATS + 1);
    check_gap(startup_at, edges[0].time, START_DELAY_MS);
    for (size_t i = 0; i < START_FLUSH_COUNT; ++i) {
        assert(edges[i].pin == FLUSH_OUTPUT_PIN);
        if (i) check_gap(edges[i-1].time, edges[i].time, START_FLUSH_GAP_MS);
    }
    for (size_t i = START_FLUSH_COUNT; i < edge_count - 1; ++i) {
        assert(edges[i].pin == TIP_OUTPUT_PIN);
        check_gap(edges[i-1].time, edges[i].time, 5000);
    }
    assert(edges[edge_count - 1].pin == FLUSH_OUTPUT_PIN);
    check_gap(edges[edge_count - 2].time, edges[edge_count - 1].time,
              FINAL_FLUSH_DELAY_MS);
    printf("Testus sequence passed: %u tips, %u markers\n",
           (unsigned)TESTUS_REPEATS, (unsigned)START_FLUSH_COUNT + 1);

    const pattern_entry_t mixed[] = {
        { 5000, TIP }, { 2000, FLUSH }, { 3000, TIP }
    };
    edge_count = 0;
    simulated_ms = 0;
    led_pending = led_changed_at = 0;
    led_lit = 0;
    startup_at = testus_mock_now_ms();
    run_sequence(startup_at, mixed, sizeof(mixed) / sizeof(mixed[0]), 2);
    assert(edge_count == START_FLUSH_COUNT + 6 + 1);
    for (size_t i = 0; i < 6; ++i) {
        const pattern_entry_t entry = mixed[i % 3];
        const size_t edge = START_FLUSH_COUNT + i;
        assert(edges[edge].pin == (entry.signal == TIP ? TIP_OUTPUT_PIN : FLUSH_OUTPUT_PIN));
        check_gap(edges[edge - 1].time, edges[edge].time, entry.delay_ms);
    }
    assert(edges[edge_count - 1].pin == FLUSH_OUTPUT_PIN);
    assert(!pulse_active);
    puts("Testus repeated mixed-signal pattern passed");
    return 0;
}
