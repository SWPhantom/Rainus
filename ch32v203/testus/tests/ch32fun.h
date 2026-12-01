#ifndef TESTUS_TEST_CH32FUN_H
#define TESTUS_TEST_CH32FUN_H
#include <stdint.h>
#define PA10 10u
#define PA12 12u
#define PA15 15u
#define FUN_LOW 0
#define FUN_HIGH 1
void testus_mock_write(uint32_t pin, int value);
#define funDigitalWrite(pin, value) testus_mock_write((pin), (value))
#endif
