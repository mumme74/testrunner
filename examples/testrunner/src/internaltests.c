/**
 * This is licensed as MIT
 * https://opensource.org/license/mit
 * @author Fredrik Johansson 2025-12-14
 */
#include "testrunner.h"

// This test assumes at least a semi working testing lib
struct Testrunner_data {
    int setUpCnt,
        tearDownCnt;
};
static struct Testrunner_data data = {0, 0};

TEST_SETUP(testrunner)

TEST_ADD_DATA(testrunner, data)


TEST_SETUP_FN(testrunner)
{
    ((struct Testrunner_data*)(testrunner.data))->setUpCnt++;
}

TEST_TEARDOWN_FN(testrunner)
{
    ((struct Testrunner_data*)(testrunner.data))->tearDownCnt++;
}

TEST(testrunner, testrunner_setUp, "setUp should have runned")
{
    struct Testrunner_data *data = (struct Testrunner_data*)testrunner.data;
    expectEQ(data->setUpCnt, 1);
    expectEQ(data->tearDownCnt, 0);
}

TEST(testrunner, testrunner_tearDown, "tearDown should have runned once")
{
    struct Testrunner_data *data = (struct Testrunner_data*)testrunner.data;
    expectEQ(data->tearDownCnt, 1);
    expectEQ(data->setUpCnt, 2);
}

TEST(testrunner, TestRedirect_in, "Testing redirect stdin")
{
    char buf[100] = {0};

    const char teststr[] = "Testing stdin redir.";

    const char *fn = test_redirect(STDIN_FILENO);

    FILE *file = fopen(fn, "w");
    fputs(teststr, file);
    fflush(file);

    fgets(buf, sizeof(teststr), stdin);

    expectEQ(buf, teststr);

    fclose(file);

    test_restore_redirect(STDIN_FILENO);
}

TEST(testrunner, TestRedirect_out, "Testing redirect stdout")
{
    char buf[100] = {0};

    const char teststr[] = "Testing stdout redir.";

    const char *fn = test_redirect(STDOUT_FILENO);
    printf("%s", teststr);
    fflush(stdout);

    FILE *file = fopen(fn, "r");
    fgets(buf, sizeof(teststr), file);

    expectEQ(buf, teststr);

    fclose(file);

    test_restore_redirect(STDOUT_FILENO);
}

TEST(testrunner, TestRedirect_err, "Testing redirect stderr")
{
    char buf[100] = {0};

    const char teststr[] = "Testing stderr redir.";

    const char *fn = test_redirect(STDERR_FILENO);
    perror(teststr);
    fflush(stderr);

    FILE *file = fopen(fn, "r");
    fgets(buf, sizeof(teststr), file);

    expectEQ(buf, teststr);

    fclose(file);

    test_restore_redirect(STDERR_FILENO);
}

TEST(testrunner, TestExpectEQ, "Should succeed as equal")
{
    expectEQ(100l, 100l); // long
    expectEQ(10ul, 10ul); // ulong
    expectEQ(100, 100); // int
    expectEQ(100u, 100u); // uint
    expectEQ('A', 'A');
    expectEQ(0.03f, 0.03f);
    expectEQ(1.03, 1.03);
    expectEQ("test str", "test str");
}

TEST(testrunner, TestExpectNE, "Should succeed if not equal")
{
    expectNE(100l, 101l); // long
    expectNE(10ul, 9ul); // ulong
    expectNE(100, 101); // int
    expectNE(100u, 101u); // uint
    expectNE('A', 'B');
    expectNE(0.03f, 0.031f);
    expectNE(1.03, 1.031);
    expectNE("test str1", "test str2");
    char *non = NULL;
    expectNE(non, "right");
    expectNE("left", non);
}

TEST(testrunner, TestExpectLT, "Should succeed if a < b")
{
    expectLT(100l, 101l); // long
    expectLT(10ul, 11ul); // ulong
    expectLT(100, 101); // int
    expectLT(100u, 101u); // uint
    expectLT('A', 'B');
    expectLT(0.03f, 0.031f);
    expectLT(1.03, 1.031);
    expectLT("test str1", "test str2");
}

TEST(testrunner, TestExpectGT, "Should succeed if a > b")
{
    expectGT(102l, 101l); // long
    expectGT(12ul, 9ul); // ulong
    expectGT(102, 101); // int
    expectGT(102u, 101u); // uint
    expectGT('C', 'B');
    expectGT(0.032f, 0.031f);
    expectGT(1.032, 1.031);
    expectGT("test str3", "test str2");
}

TEST(testrunner, TestExpectLTE, "Should succeed if a <= b")
{
    expectLTE(100l, 101l); // long
    expectLTE(100l, 100l); // long
    expectLTE(10ul, 11ul); // ulong
    expectLTE(10ul, 10ul); // ulong
    expectLTE(100, 101); // int
    expectLTE(100, 100); // int
    expectLTE(100u, 101u); // uint
    expectLTE(100u, 100u); // uint
    expectLTE('A', 'B');
    expectLTE('A', 'A');
    expectLTE(0.03f, 0.031f);
    expectLTE(0.03f, 0.03f);
    expectLTE(1.03, 1.031);
    expectLTE(1.03, 1.03);
    expectLTE("test str1", "test str2");
    expectLTE("test str1", "test str1");
}

TEST(testrunner, TestExpectGTE, "Should succeed if a >= b")
{
    expectGTE(102l, 101l); // long
    expectGTE(100l, 100l); // long
    expectGTE(12ul, 11ul); // ulong
    expectGTE(10ul, 10ul); // ulong
    expectGTE(102, 101); // int
    expectGTE(100, 100); // int
    expectGTE(102u, 101u); // uint
    expectGTE(100u, 100u); // uint
    expectGTE('C', 'B');
    expectGTE('A', 'A');
    expectGTE(0.032f, 0.031f);
    expectGTE(0.03f, 0.03f);
    expectGTE(1.032, 1.031);
    expectGTE(1.03, 1.03);
    expectGTE("test str3", "test str2");
    expectGTE("test str1", "test str1");
}

TEST(testrunner, TestExpectClose, "Should succeed as nearly equal")
{
    expectClose(0.02999999f, 0.03f);
    expectClose(1.03, 1.03000001);
}


// ------------------------------------------------------------

TEST_SETUP(testrunner_fail_expectEQ)
TEST_SETUP_FN(testrunner_fail_expectEQ)
{
    test_redirect(STDOUT_FILENO);
    test_redirect(STDERR_FILENO);
    _expect_squelsh();
    expectEQ("should fail", "true");
}
TEST_TEARDOWN_FN(testrunner_fail_expectEQ)
{
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDERR_FILENO);
}
TEST_SUITE_TEARDOWN_FN(testrunner_fail_expectEQ)
{

    test_unregister_suite(&testrunner_fail_expectEQ);
    _expect_unsquelsh();
}

TEST(testrunner_fail_expectEQ, TestSuite_failOneEQ, "Test that it fails EQ")
{
    expectEQ(test_suite_fail_cnt(&testrunner_fail_expectEQ), 1);
    expectEQ(test_suite_success_cnt(&testrunner_fail_expectEQ), 1);
    expectEQ(test_suite_run_cnt(&testrunner_fail_expectEQ), 0);
}

// ---------------------------------------------------------------------

TEST_SETUP(testrunner_fail_expectNE)
TEST_SETUP_FN(testrunner_fail_expectNE)
{
    test_redirect(STDOUT_FILENO);
    test_redirect(STDERR_FILENO);
    _expect_squelsh();
    expectNE(10, 10);
}
TEST_TEARDOWN_FN(testrunner_fail_expectNE)
{
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDERR_FILENO);
}
TEST_SUITE_TEARDOWN_FN(testrunner_fail_expectNE)
{

    test_unregister_suite(&testrunner_fail_expectNE);
    _expect_unsquelsh();
}

TEST(testrunner_fail_expectNE, TestSuite_failOneNE, "Test that it fails NE")
{
    expectEQ(test_suite_fail_cnt(&testrunner_fail_expectNE), 1);
    expectEQ(test_suite_success_cnt(&testrunner_fail_expectNE), 1);
    expectEQ(test_suite_run_cnt(&testrunner_fail_expectNE), 0);
}

// ---------------------------------------------------------------------

TEST_SETUP(testrunner_fail_expectLT)
TEST_SETUP_FN(testrunner_fail_expectLT)
{
    test_redirect(STDOUT_FILENO);
    test_redirect(STDERR_FILENO);
    _expect_squelsh();
    expectLT(10, 10);
}
TEST_TEARDOWN_FN(testrunner_fail_expectLT)
{
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDERR_FILENO);
}
TEST_SUITE_TEARDOWN_FN(testrunner_fail_expectLT)
{

    test_unregister_suite(&testrunner_fail_expectLT);
    _expect_unsquelsh();
}

TEST(testrunner_fail_expectLT, TestSuite_failOneLT, "Test that it fails LT")
{
    expectEQ(test_suite_fail_cnt(&testrunner_fail_expectLT), 1);
    expectEQ(test_suite_success_cnt(&testrunner_fail_expectLT), 1);
    expectEQ(test_suite_run_cnt(&testrunner_fail_expectLT), 0);
}

// ---------------------------------------------------------------------

TEST_SETUP(testrunner_fail_expectGT)
TEST_SETUP_FN(testrunner_fail_expectGT)
{
    test_redirect(STDOUT_FILENO);
    test_redirect(STDERR_FILENO);
    _expect_squelsh();
    expectNE(10, 10);
}
TEST_TEARDOWN_FN(testrunner_fail_expectGT)
{
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDERR_FILENO);
}
TEST_SUITE_TEARDOWN_FN(testrunner_fail_expectGT)
{

    test_unregister_suite(&testrunner_fail_expectGT);
    _expect_unsquelsh();
}

TEST(testrunner_fail_expectGT, TestSuite_failOneGT, "Test that it inc fail counter")
{
    expectEQ(test_suite_fail_cnt(&testrunner_fail_expectGT), 1);
    expectEQ(test_suite_success_cnt(&testrunner_fail_expectGT), 1);
    expectEQ(test_suite_run_cnt(&testrunner_fail_expectGT), 0);
}

// ---------------------------------------------------------------------

TEST_SETUP(testrunner_fail_expectLTE)
TEST_SETUP_FN(testrunner_fail_expectLTE)
{
    test_redirect(STDOUT_FILENO);
    test_redirect(STDERR_FILENO);
    _expect_squelsh();
    expectLTE(11, 10);
}
TEST_TEARDOWN_FN(testrunner_fail_expectLTE)
{
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDERR_FILENO);
}
TEST_SUITE_TEARDOWN_FN(testrunner_fail_expectLTE)
{

    test_unregister_suite(&testrunner_fail_expectLTE);
    _expect_unsquelsh();
}

TEST(testrunner_fail_expectLTE, TestSuite_failOneLTE, "Test that it fails LTE")
{
    expectEQ(test_suite_fail_cnt(&testrunner_fail_expectLTE), 1);
    expectEQ(test_suite_success_cnt(&testrunner_fail_expectLTE), 1);
    expectEQ(test_suite_run_cnt(&testrunner_fail_expectLTE), 0);
}

// ---------------------------------------------------------------------

TEST_SETUP(testrunner_fail_expectGTE)
TEST_SETUP_FN(testrunner_fail_expectGTE)
{
    test_redirect(STDOUT_FILENO);
    test_redirect(STDERR_FILENO);
    _expect_squelsh();
    expectNE(9, 10);
}
TEST_TEARDOWN_FN(testrunner_fail_expectGTE)
{
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDERR_FILENO);
}
TEST_SUITE_TEARDOWN_FN(testrunner_fail_expectGTE)
{

    test_unregister_suite(&testrunner_fail_expectGTE);
    _expect_unsquelsh();
}

TEST(testrunner_fail_expectGTE, TestSuite_failOneGTE, "Test that it fails GTE")
{
    expectEQ(test_suite_fail_cnt(&testrunner_fail_expectGTE), 1);
    expectEQ(test_suite_success_cnt(&testrunner_fail_expectGTE), 1);
    expectEQ(test_suite_run_cnt(&testrunner_fail_expectGTE), 0);
}

// ---------------------------------------------------------------------

TEST_SETUP(testrunner_fail_expectExit)
TEST_SETUP_FN(testrunner_fail_expectExit)
{
    test_redirect(STDOUT_FILENO);
    test_redirect(STDERR_FILENO);
    _expect_squelsh();
    expectNE(9, 10);
}
TEST_TEARDOWN_FN(testrunner_fail_expectExit)
{
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDERR_FILENO);
    _expect_unsquelsh();
}
TEST_SUITE_TEARDOWN_FN(testrunner_fail_expectExit)
{

    test_unregister_suite(&testrunner_fail_expectExit);
}

TEST(testrunner_fail_expectExit, TestSuite_continAfterExit, "Test that it wraps exit")
{
    exit(EXIT_SUCCESS);
    expectEQ(test_suite_fail_cnt(&testrunner_fail_expectGTE), 1);
    expectEQ(test_suite_success_cnt(&testrunner_fail_expectGTE), 1);
    expectEQ(test_suite_run_cnt(&testrunner_fail_expectGTE), 0);
}

void code_that_exits()
{
    // Should be used as a wrapper function for codepath that may exit.
    exit(0);
    // code hereafter won't be executed.
}

TEST(testrunner_fail_expectExit, TestSuite_checkStatusAfterExit, "Test that it wraps exit")
{
    test_run_exitable_code(code_that_exits);
    expectExit(0);
}
