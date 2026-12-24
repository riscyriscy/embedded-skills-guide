/* Seven assertions that fail and one skipped test, to show the messages of Unity. */
#include <stddef.h>
#include <stdint.h>

#include "unity.h"

void setUp(void)
{
}
void tearDown(void)
{
}

static void test_integer(void)
{
    int adc = 4094;
    TEST_ASSERT_EQUAL_INT(4095, adc);
}
static void test_hex_register(void)
{
    uint16_t ctrl = 0x1230;

    TEST_ASSERT_EQUAL_HEX16(0x1234, ctrl);
}
static void test_bytes(void)
{
    const uint8_t want[4] = {1, 2, 3, 4};
    const uint8_t got[4] = {1, 2, 9, 4};

    TEST_ASSERT_EQUAL_UINT8_ARRAY(want, got, 4);
}
static void test_bits(void)
{
    /* Only the low four bits are compared. */
    TEST_ASSERT_BITS(0x0F, 0x05, 0x0D);
}
static void test_text(void)
{
    /* Two digits are swapped. */
    TEST_ASSERT_EQUAL_STRING("OK 12", "OK 21");
}
static void test_pointer(void)
{
    const char *name = NULL;

    TEST_ASSERT_NOT_NULL(name);
}
static void test_message(void)
{
    int errors = 3;

    TEST_ASSERT_EQUAL_INT_MESSAGE(0, errors, "the converter reported errors");
}
static void test_ignored(void)
{
    /* No driver on the host yet. */
    TEST_IGNORE_MESSAGE("waiting for the driver");
}
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_integer);
    RUN_TEST(test_hex_register);
    RUN_TEST(test_bytes);
    RUN_TEST(test_bits);
    RUN_TEST(test_text);
    RUN_TEST(test_pointer);
    RUN_TEST(test_message);
    RUN_TEST(test_ignored);
    return UNITY_END();
}
