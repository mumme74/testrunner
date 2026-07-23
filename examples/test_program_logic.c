#include <stdio.h>
#include "testrunner.h"
#include "stdio_helpers.h"

#include "program_logic.h"

static char line[2048] = {0};

TEST_SETUP(inp_res)

TEST_SETUP_FN(inp_res)
{
    test_setup_redir_stdio();
}

TEST_TEARDOWN_FN(inp_res)
{
    test_restore_redir_stdio();
    memset((void*)line, 0, sizeof(line));
}

TEST(inp_res, test_one, "Should read resistor")
{
    test_write_stdin("123");
    float *res = input_resistors(1);
    expectNE((uint64_t)res, 0);
    expectEQ(res[0], 123.0f);
    free(res);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Komponent 1 i ohm: ");

}

TEST(inp_res, test_one_fail, "Should fail one")
{
    test_write_stdin("-1\n123");
    float *res = input_resistors(1);
    expectNE((uint64_t)res, 0);
    expectEQ(res[0], 123.0f);
    free(res);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Komponent 1 i ohm: Fel input, försök igen! "
                 "Tillåtet mellan: 0.01 - 1e+07\n");

}

TEST(inp_res, test_two, "Should read two resistors")
{
    test_write_stdin("123\n321");
    float *res = input_resistors(2);
    expectNE((uint64_t)res, 0);
    expectEQ(res[0], 123.0f);
    expectEQ(res[1], 321.0f);
    free(res);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Komponent 1 i ohm: Komponent 2 i ohm: ");
}

TEST(inp_res, test_three, "Should read three resistors")
{
    test_write_stdin("123\n321\n213");
    float *res = input_resistors(3);
    expectNE((uint64_t)res, 0);
    expectEQ(res[0], 123.0f);
    expectEQ(res[1], 321.0f);
    expectEQ(res[2], 213.0f);
    free(res);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Komponent 1 i ohm: Komponent 2 i ohm: Komponent 3 i ohm: ");
}

// ---------------------------------------------------------------------

TEST_SETUP(eqv_res)

TEST_SETUP_FN(eqv_res)
{
    test_setup_redir_stdio();
}

TEST_TEARDOWN_FN(eqv_res)
{
    test_restore_redir_stdio();
    memset((void*)line, 0, sizeof(line));
}

TEST(eqv_res, test_one_s, "Should calc 1 resistor S")
{
    float resistances[] = {12.0f};
    float res = equivalent_resistance(1, 'S', resistances);
    expectClose(res, 12.0f);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Ersättningsresistans:\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "12.0 ohm\n");
}

TEST(eqv_res, test_one_p, "Should calc 1 resistor P")
{
    float resistances[] = {12.0f};
    float res = equivalent_resistance(1, 'P', resistances);
    expectClose(res, 12.0f);
}

TEST(eqv_res, test_two_s, "Should calc 2 resistors S")
{
    float resistances[] = {12.0f, 0.3f};
    float res = equivalent_resistance(2, 'S', resistances);
    expectClose(res, 12.3f);
}

TEST(eqv_res, test_two_p, "Should calc 2 resistors P")
{
    float resistances[] = {100.0f, 100.0f};
    float res = equivalent_resistance(2, 'P', resistances);
    expectClose(res, 50.0f);
}

TEST(eqv_res, test_three_p, "Should calc 3 resistors P")
{
    float resistances[] = {300.0f, 300.0f, 300.0f};
    float res = equivalent_resistance(3, 'P', resistances);
    expectClose(res, 100.0f);
}

void invalid_cnt_eqv_res()
{
    float buf[1] = {1.0f};
    equivalent_resistance(0, 'S', buf);
}
TEST(eqv_res, test_invalid_cnt, "Should exit when invalid res_cnt")
{
    test_run_exitable_code(invalid_cnt_eqv_res);
    expectExit(EXIT_FAILURE);
    char *ln = test_output_line(STDERR_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Felaktiga indata till motståndsberäkning.\n");
}

void invalid_coupling_eqv_res()
{
    float buf[1] = {1.0f};
    equivalent_resistance(1, 'C', buf);
}
TEST(eqv_res, test_invalid_coupling, "Should exit when invalid coupling")
{
    test_run_exitable_code(invalid_coupling_eqv_res);
    expectExit(EXIT_FAILURE);
    char *ln = test_output_line(STDERR_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Felaktiga indata till motståndsberäkning.\n");
}

void invalid_buf_eqv_res()
{
    equivalent_resistance(1, 'S', NULL);
}
TEST(eqv_res, test_invalid_buf, "Should exit when invalid buffer")
{
    test_run_exitable_code(invalid_buf_eqv_res);
    expectExit(EXIT_FAILURE);
    char *ln = test_output_line(STDERR_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Felaktiga indata till motståndsberäkning.\n");
}

// -------------------------------------------------------------

TEST_SETUP(pow_res)

TEST_SETUP_FN(pow_res)
{
    test_setup_redir_stdio();
}

TEST_TEARDOWN_FN(pow_res)
{
    test_restore_redir_stdio();
    memset((void*)line, 0, sizeof(line));
}

TEST(pow_res, test_pwr_100V_1ohm, "Should print 10000W")
{
    print_power_consumption(100.0f, 1.0f);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Effekt:\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "10000.00 W\n");
}

TEST(pow_res, test_pwr_0V_1ohm, "Should print 0W")
{
    print_power_consumption(0.0f, 1.0f);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Effekt:\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "0.00 W\n");
}

void invalid_volt_pow_res()
{
    print_power_consumption(-1.0f, 1.0f);
}
TEST(pow_res, test_invalid_volt, "Should exit when invalid volt")
{
    test_run_exitable_code(invalid_volt_pow_res);
    expectExit(EXIT_FAILURE);
    char *ln = test_output_line(STDERR_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Felaktiga indata till effektberäkning.\n");
}


void invalid_resistance_pow_res()
{
    print_power_consumption(1.0f, -1.0f);
}
TEST(pow_res, test_invalid_res, "Should exit when invalid resistance")
{
    test_run_exitable_code(invalid_resistance_pow_res);
    expectExit(EXIT_FAILURE);
    char *ln = test_output_line(STDERR_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Felaktiga indata till effektberäkning.\n");
}

// ---------------------------------------------------------------

TEST_SETUP(e12_res)

TEST_SETUP_FN(e12_res)
{
    test_setup_redir_stdio();
}

TEST_TEARDOWN_FN(e12_res)
{
    test_restore_redir_stdio();
    memset((void*)line, 0, sizeof(line));
}

TEST(e12_res, test_e12_one, "Should give one e12 suggestion")
{
    print_e12_resistances(0.33f);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Ersättningsresistanser i E12 serien kopplade i serie.\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "0.33\n");
}

TEST(e12_res, test_e12_two, "Should give two e12 suggestions")
{
    print_e12_resistances(133.0f);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Ersättningsresistanser i E12 serien kopplade i serie.\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "100\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "33\n");
}

TEST(e12_res, test_e12_three, "Should give three e12 suggestions")
{
    print_e12_resistances(133.33f);
    char *ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Ersättningsresistanser i E12 serien kopplade i serie.\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "100\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "33\n");
    ln = test_output_line(STDOUT_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "0.33\n");
}

void invalid_resistance_e12_res()
{
    print_e12_resistances(-1.0f);
}
TEST(e12_res, test_invalid_e12res, "Should exit when invalid resistance")
{
    test_run_exitable_code(invalid_resistance_e12_res);
    expectExit(EXIT_FAILURE);
    char *ln = test_output_line(STDERR_FILENO, line, sizeof(line)-1);
    expectEQ(ln, "Fel inträffade vid beräkning av E12 resistorer.\n");
}

