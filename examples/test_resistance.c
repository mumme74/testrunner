#include "testrunner.h"
#include "resistance.h"


TEST_SETUP(resistance)

TEST(resistance, res_calc_one_S, "Should calc with one resistor in series")
{
    float array[] = {1.0f};
    float res = calc_resistance(1, 'S', array);
    expectEQ(res, 1.0f);
}

TEST(resistance, res_calc_one_P, "Should calc with one resistor in parallel")
{
    float array[] = {1.0f};
    float res = calc_resistance(1, 'P', array);
    expectEQ(res, 1.0f);
}

TEST(resistance, res_calc_0s, "Should return -1 with zero count, in series")
{
    float array[] = {1.0f};
    float res = calc_resistance(0, 'S', array);
    expectEQ(res, -1.0f);
}

TEST(resistance, res_calc_0p, "Should return -1 with zero count, in parallel")
{
    float array[] = {1.0f};
    float res = calc_resistance(0, 'P', array);
    expectEQ(res, -1.0f);
}

TEST(resistance, res_calc_null, "Should return -1 with null array, in parallel")
{
    float res = calc_resistance(0, 'P', NULL);
    expectEQ(res, -1.0f);
}

TEST(resistance, res_calc_connI, "Should return -1 with invalid coupling")
{
    float array[] = {1.0f};
    float res = calc_resistance(0, 'I', array);
    expectEQ(res, -1.0f);
}

TEST(resistance, res_calc_connNull, "Should return -1 with nullchar coupling")
{
    float array[] = {1.0f};
    float res = calc_resistance(0, '\0', array);
    expectEQ(res, -1.0f);
}

TEST(resistance, res_calc_zero_resS, "Should return 0 ohm")
{
    float array[] = {0.0f};
    float res = calc_resistance(1, 'S', array);
    expectEQ(res, 0.0f);
}

TEST(resistance, res_calc_zero_resP, "Should return 0 ohm")
{
    float array[] = {0.0f};
    float res = calc_resistance(1, 'P', array);
    expectEQ(res, 0.0f);
}

TEST(resistance, res_calc_zero_resS_many, "Should return 0.1 ohm")
{
    float array[] = {0.0f, 0.0f, 0.1f};
    float res = calc_resistance(3, 'S', array);
    expectEQ(res, 0.1f);
}

TEST(resistance, res_calc_zero_resP_many, "Should return 0 ohm")
{
    float array[] = {0.0f, 0.0f};
    float res = calc_resistance(2, 'P', array);
    expectEQ(res, 0.0f);
}

TEST(resistance, res_calc_zero_vluP, "Should return 0 with zero as a resistor")
{
    float array[] = {1.0f, 1.0f, 0.0f};
    float res = calc_resistance(3, 'P', array);
    expectEQ(res, 0.0f);
}

TEST(resistance, res_calc_2s, "Should calculate 2 in series")
{
    float array[] = {1.0f, 2.0f};
    float res = calc_resistance(2, 'S', array);
    expectEQ(res, 3.0f);
}

TEST(resistance, res_calc_2p, "Should calculate 2 in parallel")
{
    float array[] = {1.0f, 3.0f};
    float res = calc_resistance(2, 'P', array);
    expectEQ(res, 0.75f);
}

TEST(resistance, res_calc_10s, "Should calculate 10 in series")
{
    float array[] = {
        10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
        10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
    };
    float res = calc_resistance(10, 'S', array);
    expectEQ(res, 100.0f);
}

TEST(resistance, res_calc_10p, "Should calculate 10 in parallel")
{
    float array[] = {
        10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
        10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
    };
    float res = calc_resistance(10, 'P', array);
    expectClose(res, 1.0f);
}
