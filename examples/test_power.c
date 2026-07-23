#include "testrunner.h"
#include "power.h"


TEST_SETUP(powerI)

TEST(powerI, pow_I_from1V, "Should calculate power from current (I)")
{
    float res = calc_power_i(1.0f, 1.0f);
    expectClose(res, 1.0f);
}

TEST(powerI, pow_I_from100V, "Should calculate power from current (I)")
{
    float res = calc_power_i(100.0f, 1.0f);
    expectClose(res, 100.0f);
}

TEST(powerI, pow_I_from100A, "Should calculate power from current (I)")
{
    float res = calc_power_i(1.0f, 100.0f);
    expectClose(res, 100.0f);
}

TEST(powerI, pow_I_from100A_100V, "Should calculate power from current (I)")
{
    float res = calc_power_i(100.0f, 100.0f);
    expectClose(res, 10000.0f);
}

TEST(powerI, pow_I_volt0, "Should calculate power for 0 volt")
{
    float res = calc_power_i(0.0f, 100.0f);
    expectEQ(res, 0.0f);
}

TEST(powerI, pow_I_amps0, "Should calculate power from zero current")
{
    float res = calc_power_i(100.0f, 0.0f);
    expectEQ(res, 0.0f);
}

TEST(powerI, pow_I_neg_volt, "Should return -1 if volt is negative")
{
    float res = calc_power_i(-1.0f, 100.0f);
    expectEQ(res, -1.0f);
}

TEST(powerI, pow_I_neg_amps, "Should return -1 if amps is negative")
{
    float res = calc_power_i(100.0f, -1.0f);
    expectEQ(res, -1.0f);
}

TEST(powerI, pow_I_neg_amps_neg_volts, "Should return -1 if amps & volt is negative")
{
    float res = calc_power_i(-1.0f, -1.0f);
    expectEQ(res, -1.0f);
}

// ---------------------------------------------------------

TEST_SETUP(powerR)

TEST(powerR, pow_R_1volt_1ohm, "Should calculate P from U & R")
{
    float res = calc_power_r(1.0f, 1.0f);
    expectClose(res, 1.0f);
}

TEST(powerR, pow_R_1volt_100ohm, "Should calculate P from U & R")
{
    float res = calc_power_r(1.0f, 100.0f);
    expectClose(res, 0.01f);
}

TEST(powerR, pow_R_100volt_1ohm, "Should calculate P from U & R")
{
    float res = calc_power_r(100.0f, 1.0f);
    expectClose(res, 10000.0f);
}

TEST(powerR, pow_R_0_1volt_0_1ohm, "Should calculate P from U & R")
{
    float res = calc_power_r(0.1f, 0.1f);
    expectClose(res, 0.1f);
}

TEST(powerR, pow_R_0volt_100ohm, "Should calculate zero")
{
    float res = calc_power_r(0.0f, 1.0f);
    expectEQ(res, 0.0f);
}

TEST(powerR, pow_R_100volt_0ohm, "Should calculate zero")
{
    float res = calc_power_r(100.0f, 0.0f);
    expectEQ(res, 0.0f);
}

TEST(powerR, pow_R_neg1v_100ohm, "Should return -1 when negative volt")
{
    float res = calc_power_r(-1.0f, 100.0f);
    expectEQ(res, -1.0f);
}

TEST(powerR, pow_R_100volt_neg1ohm, "Should return -1 when negative volt")
{
    float res = calc_power_r(100.0f, -1.0f);
    expectEQ(res, -1.0f);
}

TEST(powerR, pow_R_neg1v_neg1ohm, "Should return -1 when negative volt")
{
    float res = calc_power_r(-1.0f, -1.0f);
    expectEQ(res, -1.0f);
}
