#include "testrunner.h"
#include "component.h"

#define RES_ARRAY_LEN 3

TEST_SETUP(component)

TEST(component, test_matching_one, "Should need 1 resistor")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(27.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 27.0f);
    expectClose(vlus[1], 0.0f);
    expectClose(vlus[2], 0.0f);
}

TEST(component, test_matching_two, "Should need 2 resistors")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(30.3f, vlus);
    expectEQ(cnt, 2);
    expectClose(vlus[0], 27.0f);
    expectClose(vlus[1], 3.3f);
    expectClose(vlus[2], 0.0f);
}

TEST(component, test_matching_three, "Should need 3 resistors")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(30.69f, vlus);
    expectEQ(cnt, 3);
    expectClose(vlus[0], 27.0f);
    expectClose(vlus[1], 3.3f);
    expectClose(vlus[2], 0.39f);
}

TEST(component, test_matching_one_zero_ohm, "Should need one 0ohm res")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(0.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 0.0f);
    expectClose(vlus[1], 0.0f);
    expectClose(vlus[2], 0.0f);
}

TEST(component, test_matching_one_001, "Should need 1 resistor 0.01ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(0.047f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 0.047f);
}

TEST(component, test_matching_one_01, "Should need 1 resistor 0.1ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(0.47f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 0.47f);
}

TEST(component, test_matching_one_1, "Should need 1 resistor 1ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(4.7f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 4.7f);
}

TEST(component, test_matching_one_10, "Should need 1 resistor 10ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(47.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 47.0f);
}

TEST(component, test_matching_one_100, "Should need 1 resistor 100ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(470.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 470.0f);
}

TEST(component, test_matching_one_1000, "Should need 1 resistor 1000ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(8200.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 8200.0f);
}

TEST(component, test_matching_one_10000, "Should need 1 resistor 10000ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(82000.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 82000.0f);
}

TEST(component, test_matching_one_100000, "Should need 1 resistor 100000ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(820000.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 820000.0f);
}

TEST(component, test_matching_one_1000000, "Should need 1 resistor 1000000ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(8200000.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 8200000.0f);
}

TEST(component, test_matching_one_10000000, "Should need 1 resistor 10000000ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(82000000.0f, vlus);
    expectEQ(cnt, 1);
    expectClose(vlus[0], 82000000.0f);
}

TEST(component, test_matching_two_lt_1, "Should need 2 resistor < 1ohm range")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(0.94f, vlus);
    expectEQ(cnt, 2);
    expectClose(vlus[0], 0.82f);
    expectClose(vlus[1], 0.12f);
}

// -----------------------------------------------------------------

TEST_SETUP(component_bad_input)

TEST(component_bad_input, arr_nullptr, "Should give 0 as count")
{
    int cnt = e_resistance(22.0f, NULL);
    expectEQ(cnt, 0);
}

TEST(component_bad_input, upper_threshold, "Should give max E12")
{
    float vlu[RES_ARRAY_LEN] = {0.0f};
    int cnt = e_resistance(4e8, vlu);
    expectEQ(cnt, 3);
    expectClose(vlu[0], 8.2e7);
    expectClose(vlu[1], 8.2e7);
    expectClose(vlu[2], 8.2e7);
}

TEST(component_bad_input, neg_res, "Should give 0 as count when negative ohm")
{
    float vlus[RES_ARRAY_LEN] = {3.0f, 3.0f, 3.0f};
    int cnt = e_resistance(-22.0f, vlus);
    expectEQ(cnt, 0);
    expectEQ(vlus[0], 0.0f);
    expectEQ(vlus[1], 0.0f);
    expectEQ(vlus[2], 0.0f);
}
