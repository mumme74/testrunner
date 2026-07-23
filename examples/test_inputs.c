#include <stdio.h>
#include <stdlib.h>

#include "testrunner.h"
#include "inputs.h"
#include "stdio_helpers.h"


TEST_SETUP(int_inputs)

TEST_SETUP_FN(int_inputs)
{
    test_setup_redir_stdio();
}

TEST_TEARDOWN_FN(int_inputs)
{
    test_restore_redir_stdio();
}

TEST(int_inputs, test_prompt, "Should print prompt given and return input")
{
    test_write_stdin("1\n");
    int num = int_input("Test a prompt", 0, 10);
    fflush(stdout);
    expectEQ(num, 1);
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(int_inputs, test_prompt_min, "Should block below min")
{
    test_write_stdin("1\n2\n");
    int num = int_input("Test a prompt", 2, 10);
    fflush(stdout);
    expectEQ(num, 2);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 2 - 10\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(int_inputs, test_prompt_max, "Should block above max")
{
    test_write_stdin("11\n10\n");
    int num = int_input("Test a prompt", 2, 10);
    fflush(stdout);
    expectEQ(num, 10);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 2 - 10\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(int_inputs, test_prompt_min2, "Should block below min 2 times")
{
    test_write_stdin("1\n2\n3\n");
    int num = int_input("Test a prompt", 3, 10);
    fflush(stdout);
    expectEQ(num, 3);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 3 - 10\n");
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 3 - 10\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(int_inputs, test_prompt_bad, "Should block block with bad input")
{
    test_write_stdin("two\n2\n");
    int num = int_input("Test a prompt", 0, 10);
    fflush(stdout);
    expectEQ(num, 2);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 0 - 10\n");
    test_expect_output_line(STDOUT_FILENO,  "Test a prompt: ");
}

// -------------------------------------------------------

TEST_SETUP(float_inputs)

TEST_SETUP_FN(float_inputs)
{
    files[STDIN_FILENO]  = test_redirect(STDIN_FILENO);
    files[STDOUT_FILENO] = test_redirect(STDOUT_FILENO);
    fds[STDIN_FILENO]    = fopen(files[STDIN_FILENO], "w+");
    fds[STDOUT_FILENO]   = fopen(files[STDOUT_FILENO], "r+");
}

TEST_TEARDOWN_FN(float_inputs)
{
    fclose(fds[STDIN_FILENO]);
    fclose(fds[STDOUT_FILENO]);
    fds[STDIN_FILENO] = fds[STDOUT_FILENO] = NULL;

    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDIN_FILENO);
}

TEST(float_inputs, test_flt_prompt, "Should print prompt given and return input")
{
    test_write_stdin("1\n");
    float num = float_input("Test a prompt", 0.0f, 10.0f);
    fflush(stdout);
    expectEQ(num, 1.0f);
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(float_inputs, test_prompt_flt_min, "Should block below min")
{
    test_write_stdin("1.0\n2.0\n");
    float num = float_input("Test a prompt", 2.0f, 10.0f);
    fflush(stdout);
    expectEQ(num, 2.0f);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 2 - 10\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(float_inputs, test_prompt_flt_max, "Should block above max")
{
    test_write_stdin("11.0\n10.0\n");
    float num = float_input("Test a prompt", 2.0f, 10.0f);
    fflush(stdout);
    expectEQ(num, 10.0f);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 2 - 10\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(float_inputs, test_prompt_flt_min2, "Should block below min 2 times")
{
    test_write_stdin("1\n2\n3\n");
    float num = float_input("Test a prompt", 3.0f, 10.0f);
    fflush(stdout);
    expectEQ(num, 3);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 3 - 10\n");
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 3 - 10\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}


TEST(float_inputs, test_prompt_bad_flt, "Should block block with bad input")
{
    test_write_stdin("two\n2.0\n");
    int num = float_input("Test a prompt", 0.0f, 10.0f);
    fflush(stdout);
    expectEQ(num, 2);
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtet mellan: 0 - 10\n");
    test_expect_output_line(STDOUT_FILENO,  "Test a prompt: ");
}

// -------------------------------------------------------

TEST_SETUP(char_inputs)

TEST_SETUP_FN(char_inputs)
{
    files[STDIN_FILENO]  = test_redirect(STDIN_FILENO);
    files[STDOUT_FILENO] = test_redirect(STDOUT_FILENO);
    fds[STDIN_FILENO]    = fopen(files[STDIN_FILENO], "w+");
    fds[STDOUT_FILENO]   = fopen(files[STDOUT_FILENO], "r+");
}

TEST_TEARDOWN_FN(char_inputs)
{
    fclose(fds[STDIN_FILENO]);
    fclose(fds[STDOUT_FILENO]);
    fds[STDIN_FILENO] = fds[STDOUT_FILENO] = NULL;

    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDIN_FILENO);
}

TEST(char_inputs, test_chr_prompt, "Should print prompt given and return input")
{
    test_write_stdin("a\n");
    char ch = char_input("Test a prompt", NULL);
    fflush(stdout);
    expectEQ(ch, 'a');
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(char_inputs, test_prompt_chr_min, "Should block not allowed char")
{
    test_write_stdin("d\nc\n");
    char ch = char_input("Test a prompt", "abc");
    fflush(stdout);
    expectEQ(ch, 'c');
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtna värden [a b c]\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(char_inputs, test_prompt_chr_max, "Should block above max")
{
    test_write_stdin("d\na\n");
    char ch = char_input("Test a prompt", "abc");
    fflush(stdout);
    expectEQ(ch, 'a');
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtna värden [a b c]\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(char_inputs, test_prompt_chr_min2, "Should block below min 2 times")
{
    test_write_stdin("a\nb\nd\n");
    char ch = char_input("Test a prompt", "cde");
    fflush(stdout);
    expectEQ(ch, 'd');
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtna värden [c d e]\n");
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtna värden [c d e]\n");
    test_expect_output_line(STDOUT_FILENO, "Test a prompt: ");
}

TEST(int_inputs, test_prompt_bad_ch, "Should block block with bad input")
{
    test_write_stdin("\b\na\n");
    char ch = char_input("Test a prompt", "ab");
    fflush(stdout);
    expectEQ(ch, 'a');
    test_expect_output_line(STDOUT_FILENO,
        "Test a prompt: Fel input, försök igen! Tillåtna värden [a b]\n");
    test_expect_output_line(STDOUT_FILENO,  "Test a prompt: ");
}