
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <assert.h>
#include <math.h>
#include <stdnoreturn.h>
#include <setjmp.h>
#ifdef _WIN32
# include <Windows.h>
# define pipe(x) _pipe(x, 4096, O_BINARY)
# define fileno _fileno
# define dup2 _dup2
# define read _read
# define fdopen _fdopen
# define open _open
# define unlink _unlink
# ifndef O_RDWR
#  define O_RDWR _O_RDWR
# endif
# ifndef O_CREAT
#  define O_CREAT _O_CREAT
# endif
# ifndef O_APPEND
#  define O_APPEND _O_APPEND
# endif
# define FOREACH_TESTSUITE_INIT_FN for (int i = _test_suite_cnt-1; i > -1; --i)
# define FOREACH_TESTFN_INIT_FN for (int i = _test_func_cnt-1; i > -1; --i)
#else
# include <unistd.h>
# define FOREACH_TESTSUITE_INIT_FN for (int i = 0; i < _test_suite_cnt; ++i)
# define FOREACH_TESTFN_INIT_FN for (int i = 0; i < _test_func_cnt; ++i)
#endif

#include "testrunner.h"

// -----------------------------------------------
// local to this file

static const double CLOSE_ENOUGH = 0.0009999999;

// statics
static TestSuite *first_suite = NULL;
static TestSuite *next_suite = NULL;
static TestSuite *cur_suite = NULL;
static const TestFn *cur_test_fn = NULL;
static size_t suites_cnt = 0;
static int is_verbose = 0;
static FILE *inbuf = NULL;
static FILE *outbuf = NULL;
static FILE *errbuf = NULL;
static int squelsh = 0;
static int saved_fd[3] = {-1, -1, -1};
static int opened_fd[3] = {-1, -1, -1};
static int exit_status_code = -1,
           may_exit_active = 0;
static jmp_buf exit_jmp_buf,
               may_exit;
static const char filename_redirs[3][7] = {
    "__log0", "__log1", "__log2"
};

static void print_res(const char *label, int runned,
                      int failed, int succeeded)
{
    const char *msg_ch = failed == 0 ? "✅" : "❌";
    fprintf(outbuf,
            "Result for %s %s\n"
            " test runned: %d\n"
            " expects failed: %d\n"
            " expects succeeded: %d\n",
            label, msg_ch, runned, failed, succeeded);
}

/// @brief Handle suite linked list add
/// @param suite The suite to add
static void add_suite(TestSuite *suite)
{
    if (next_suite)
        next_suite->next_suite = suite;
    else
        first_suite = suite;

    next_suite = suite;
    suites_cnt++;

    cur_suite = suite;
}

static const char* _expect_op_str(enum _ExpectOp op)
{
    switch (op) {
    case _expect_op_EQ: return "==";
    case _expect_op_NE: return "!=";
    case _expect_op_LT: return "<";
    case _expect_op_GT: return ">";
    case _expect_op_LTE: return "<=";
    case _expect_op_GTE: return ">=";
    case _expect_op_CLOSE: return "≈≈";
    default: return "*Unknown operator*";
    }
}

/// @brief Call from an expect, used internally
/// @param left The left value as a string
/// @param right The right value as a string
/// @param success True if it was a success
/// @param op The operator used
/// @param file The file where the test function where
/// @param line The line at which this expect was written.
static void _expect_res(const char* left, const char *right,
                int success, enum _ExpectOp op,
                const char* file, int line)
{

    if (!success) {
        if (!squelsh)
            fprintf(outbuf,
                "\n❌ %s%s%s\n"
                "  Fails: %s.%s\n"
                "  Should: %s\n"
                "  At line: %d in %s\n",
                left, _expect_op_str(op), right,
                cur_suite->name, cur_test_fn->name,
                cur_test_fn->description,
                line, file);
        cur_suite->fail_cnt++;

    } else {
        if (is_verbose && !squelsh)
            fprintf(outbuf, "✅ %s%s%s\n",
                    left, _expect_op_str(op), right);
        cur_suite->success_cnt++;
    }
}

void testfn_unexpected_exit()
{
    if (!squelsh) {
        fprintf(outbuf,
                "\n❌ %s.%s unexpectedly called exit.\nIn file: %s.\n\n",
                cur_suite->name,
                cur_test_fn->name,
                cur_suite->file);

        cur_suite->fail_cnt++;
    }
}

static void default_setUp() { }
static void default_tearDown() { }
static void default_suiteSetUp() { }
static void default_suiteTearDown() { }

// -------------------------------------------------
// global

// gets set by macros when defining a testsuite/testfunction
int _test_suite_cnt = 0;
TestSetUp _test_suites[MAX_TEST_SUITES] = {0};
int _test_func_cnt = 0;
TestFnType _test_funcs[MAX_TEST_FUNCS] = {0};

void test_init(int verbose)
{
    is_verbose = verbose;
    inbuf = stdin;
    outbuf = stdout;
    errbuf = stderr;

    // initialize registered suites and functions
    FOREACH_TESTSUITE_INIT_FN
        _test_suites[i]();
    FOREACH_TESTFN_INIT_FN
        _test_funcs[i]();
}

void test_destroy()
{
    for (TestSuite *suite = first_suite;
        suite != NULL;
        suite = suite->next_suite)
    {
        test_suite_destroy(suite);
    }
}

int test_unregister_suite(TestSuite *suite)
{
    TestSuite *prev = NULL;
    for (TestSuite *s = first_suite;
        s != NULL;
        s = s->next_suite)
    {
        if (s == suite) {
            if (prev)
                prev->next_suite = s->next_suite;
            else
                first_suite = s->next_suite;

            suites_cnt--;

            return 1;
        }

        prev = s;
    }

    return 0;
}

TestSuite* test_current_suite()
{
    return cur_suite;
}

const TestFn* test_current_test_fn()
{
    return cur_test_fn;
}

size_t test_suites_cnt()
{
    return suites_cnt;
}

const char* test_redirect(int fno)
{
    assert(fno >= STDIN_FILENO && fno <= STDERR_FILENO);
    // must not be already redirected
    assert(saved_fd[fno] == -1);

    int res = 0,
        fd = -1;

    // save for later, when restore is used
    saved_fd[fno] = dup(fno);

    // create a temporary file
    fd = open(filename_redirs[fno], O_RDWR|O_CREAT|O_APPEND, 0600);
    assert(fd > -1);
    opened_fd[fno] = fd;

    // close old stdout and redirect out to this
    res = dup2(fd, fno);
    assert(res != -1);

    FILE *file = fdopen(saved_fd[fno], "a+"),
         *new_file = fdopen(fd, "a+");
    switch (fno) {
    case STDIN_FILENO: inbuf = file; stdin = new_file; break;
    case STDOUT_FILENO: outbuf = file; stdout = new_file; break;
    case STDERR_FILENO: errbuf = file; stderr = new_file; break;
    }

    return filename_redirs[fno];
}

void test_restore_redirect(int fno)
{
    // ensure it is redirected
    assert(fno >= STDIN_FILENO && fno <= STDERR_FILENO);
    assert(saved_fd[fno] != -1);

    int res = dup2(saved_fd[fno], fno);
    assert(res != -1);

    saved_fd[fno] = -1;

    close(opened_fd[fno]);

    switch (fno) {
    case STDIN_FILENO: stdin = inbuf; inbuf=stdin; break;
    case STDOUT_FILENO: stdout = outbuf; outbuf=stdout; break;
    case STDERR_FILENO: stderr = errbuf; errbuf=stderr; break;
    }

    assert(!unlink(filename_redirs[fno]));
}

void test_list_suites()
{
    for (const TestSuite* suite = first_suite;
         suite != NULL; suite = suite->next_suite
    ) {
        fprintf(outbuf, "Suite: %s\n", suite->name);
        for (const TestFn *fn = suite->first_test;
             fn != NULL; fn = fn->next
        ) {
            fprintf(outbuf, "  %s\n", fn->name);
        }
        fprintf(outbuf, "-----------------------\n");
    }
}


// --------------------------------------------------
// function for TestFn

void test_fn_init(TestFn *test_fn, TestFnType fn,
                  const char *name, const char *description)
{
    test_fn->fn = fn;
    test_fn->name = name;
    test_fn->description = description;
}

// --------------------------------------------------
// functions for TestSuite

void test_suite_init(TestSuite *suite, const char *name, const char *file)
{
    suite->fail_cnt = suite->success_cnt = suite->run_cnt = 0;
    suite->file = file;
    suite->name = name;
    suite->setUp = default_setUp;
    suite->tearDown = default_tearDown;
    suite->suiteSetUp = default_suiteSetUp;
    suite->suiteTearDown = default_suiteTearDown;
    suite->data = NULL;
    suite->next_suite = NULL;
    add_suite(suite);
}

void test_suite_destroy(TestSuite *suite)
{
    (void)suite;
    // Possible free code if necessary in the future
}

void test_suite_register_test(TestSuite *suite, TestFn *fn)
{
    if (!suite->last_test) {
        suite->first_test = fn;
        suite->last_test = fn;
    } else {
        suite->last_test->next = fn;
        suite->last_test = fn;
    }

    suite->test_cnt++;
}

const char* test_suite_name(const TestSuite *suite)
{
    return suite->name;
}

const char* test_suite_file(const TestSuite *suite)
{
    return suite->name;
}

int test_suite_fail_cnt(const TestSuite *suite)
{
    return suite->fail_cnt;
}

int test_suite_run_cnt(const TestSuite *suite)
{
    return suite->run_cnt;
}

int test_suite_success_cnt(const TestSuite *suite)
{
    return suite->success_cnt;
}

void test_suite_run_tests(TestSuite *suite, const char *filter)
{
    cur_suite = suite; // assumes syncronous code

    size_t len = filter ? strnlen(filter, 100) : 0;

    for (const TestFn *fn = suite->first_test;
        fn != NULL;
        fn = fn->next)
    {
        if (!filter || strncmp(fn->name, filter, len) == 0) {
            cur_test_fn = fn;

            if (is_verbose)
                fprintf(outbuf, "Running test %s.%s\n", suite->name, fn->name);

            suite->setUp();
            int test_fn_exit_jmp_cnt = setjmp(exit_jmp_buf);
            if (test_fn_exit_jmp_cnt < 1)
                fn->fn();
            else
                testfn_unexpected_exit();
            suite->tearDown();

            if (is_verbose)
                fprintf(outbuf, "--------------------\n");

            suite->run_cnt++;
            exit_status_code = -1;
        }
    }
}

int test_run_suites(const char *filter)
{
    int total_runned = 0,
        total_fails = 0,
        total_succeeded = 0;

    for (TestSuite *suite = first_suite;
        suite != NULL;
        suite = suite->next_suite)
    {
        if (is_verbose)
            fprintf(outbuf, "Running suite %s\n", suite->name);
        suite->suiteSetUp();

        test_suite_run_tests(suite, filter);

        if (!squelsh) {
            total_fails += test_suite_fail_cnt(suite);
            total_runned += test_suite_run_cnt(suite);
            total_succeeded += test_suite_success_cnt(suite);
        }

        if (is_verbose && !squelsh)
            print_res(test_suite_name(suite),
                      test_suite_run_cnt(suite),
                      test_suite_fail_cnt(suite),
                      test_suite_success_cnt(suite));

        if (is_verbose)
            fprintf(outbuf, "----------------------------------------\n");

        suite->suiteTearDown();
    }

    print_res("All suites", total_runned, total_fails, total_succeeded);

    return total_fails ? 1 : 0;
}

void test_run_exitable_code(TestFnType fn)
{
    may_exit_active = 1;
    if (setjmp(may_exit) < 1)
        fn();
    may_exit_active = 0;
}

// ----------------------------------------------
// expect functions

void _expect_exit(int status_code, const char *file, int line) {
    int success = exit_status_code == status_code;

    char lbuf[30] = {0},
         rbuf[30] = {0};

    sprintf(lbuf, "%d", exit_status_code);
    sprintf(rbuf, "%d", status_code);

    _expect_res(lbuf, rbuf, success, _expect_op_EQ, file, line);
}

void _expect_ulong(uint64_t left, uint64_t right,
                   enum _ExpectOp op,
                   const char *file, int line)
{
    int success = 0;

    switch (op) {
    case _expect_op_EQ:
        success = left == right;
        break;
    case _expect_op_NE:
        success = left != right;
        break;
    case _expect_op_LT:
        success = left < right;
        break;
    case _expect_op_GT:
        success = left > right;
        break;
    case _expect_op_LTE:
        success = left <= right;
        break;
    case _expect_op_GTE:
        success = left >= right;
        break;
    default:
        fprintf(errbuf, "Unrecognized operator in expect: %d\n", op);
        exit(EXIT_FAILURE);
    }

    char lbuf[30] = {0},
         rbuf[30] = {0};

    sprintf(lbuf, "%zu", left);
    sprintf(rbuf, "%zu", right);

    _expect_res(lbuf, rbuf, success, op, file, line);
}

void _expect_long(int64_t left, int64_t right,
                   enum _ExpectOp op,
                   const char *file, int line)
{

    int success = 0;

    switch (op) {
    case _expect_op_EQ:
        success = left == right;
        break;
    case _expect_op_NE:
        success = left != right;
        break;
    case _expect_op_LT:
        success = left < right;
        break;
    case _expect_op_GT:
        success = left > right;
        break;
    case _expect_op_LTE:
        success = left <= right;
        break;
    case _expect_op_GTE:
        success = left >= right;
        break;
    default:
        fprintf(errbuf, "Unrecognized operator in expect: %d\n", op);
        exit(EXIT_FAILURE);
    }

    char lbuf[30] = {0},
         rbuf[30] = {0};

    sprintf(lbuf, "%zd", left);
    sprintf(rbuf, "%zd", right);

    _expect_res(lbuf, rbuf, success, op, file, line);
}

void _expect_char(char left, char right,
                   enum _ExpectOp op,
                   const char *file, int line)
{
    int success = 0;

    switch (op) {
    case _expect_op_EQ:
        success = left == right;
        break;
    case _expect_op_NE:
        success = left != right;
        break;
    case _expect_op_LT:
        success = left < right;
        break;
    case _expect_op_GT:
        success = left > right;
        break;
    case _expect_op_LTE:
        success = left <= right;
        break;
    case _expect_op_GTE:
        success = left >= right;
        break;
    default:
        fprintf(errbuf, "Unrecognized operator in expect: %d\n", op);
        exit(EXIT_FAILURE);
    }

    char lbuf[30] = {0},
         rbuf[30] = {0};

    sprintf(lbuf, "%c(%u)", left, left);
    sprintf(rbuf, "%c(%u)", right, right);

    _expect_res(lbuf, rbuf, success, op, file, line);
}

void _expect_dbl(double left, double right,
                   enum _ExpectOp op,
                   const char *file, int line)
{

    int success = 0;

    switch (op) {
    case _expect_op_CLOSE:
        success = fabs(left - right) < CLOSE_ENOUGH;
        break;
    case _expect_op_EQ:
        success = left == right;
        break;
    case _expect_op_NE:
        success = left != right;
        break;
    case _expect_op_LT:
        success = left < right;
        break;
    case _expect_op_GT:
        success = left > right;
        break;
    case _expect_op_LTE:
        success = left <= right;
        break;
    case _expect_op_GTE:
        success = left >= right;
        break;
    default:
        fprintf(errbuf, "Unrecognized operator in expect: %d\n", op);
        exit(EXIT_FAILURE);
    }

    char lbuf[30] = {0},
         rbuf[30] = {0};

    sprintf(lbuf, "%lf", left);
    sprintf(rbuf, "%lf", right);

    _expect_res(lbuf, rbuf, success, op, file, line);
}

void _expect_str(const char *left, const char *right,
                   enum _ExpectOp op,
                   const char *file, int line)
{

    int success = 0;
    if ((!left && right) || (left && !right)) {
        success = op == _expect_op_NE ? 1 : 0;
        _expect_res(left, right, success, op, file, line);
        return;
    } else if (!left && !right) {
        success = op == _expect_op_EQ ? 1 : 0;
        _expect_res("NULL", "NULL", true, op, file, line);
        return;
    }

    switch (op) {
    case _expect_op_EQ:
        success = strcmp(left, right) == 0;
        break;
    case _expect_op_NE:
        success = strcmp(left, right) != 0;
        break;
    case _expect_op_LT:
        success = strcmp(left, right) < 0;
        break;
    case _expect_op_GT:
        success = strcmp(left, right) > 0;
        break;
    case _expect_op_LTE:
        success = strcmp(left, right) <= 0;
        break;
    case _expect_op_GTE:
        success = strcmp(left, right) >= 0;
        break;
    default:
        fprintf(errbuf, "Unrecognized operator in expect: %d\n", op);
        exit(EXIT_FAILURE);
    }


    char lbuf[30] = {0},
         rbuf[30] = {0};
    size_t llen = strnlen(left, 26),
           rlen = strnlen(right, 26);

    memcpy(lbuf, left, llen);
    memcpy(rbuf, right, rlen);
    if (llen == 26) memcpy(&lbuf[26], "...", 4);
    if (rlen == 26) memcpy(&rbuf[26], "...", 4);

    _expect_res(left, right, success, op, file, line);
}

void _expect_ptr(void* left, void* right,
                   enum _ExpectOp op,
                   const char *file, int line)
{
    int success = 0;

    switch (op) {
    case _expect_op_EQ:
        success = left == right;
        break;
    case _expect_op_NE:
        success = left != right;
        break;
    case _expect_op_LT:
        success = left < right;
        break;
    case _expect_op_GT:
        success = left > right;
        break;
    case _expect_op_LTE:
        success = left <= right;
        break;
    case _expect_op_GTE:
        success = left >= right;
        break;
    default:
        fprintf(errbuf, "Unrecognized operator in expect: %d\n", op);
        exit(EXIT_FAILURE);
    }

    char lbuf[30] = {0},
         rbuf[30] = {0};

    sprintf(lbuf, "%p", left);
    sprintf(rbuf, "%p", right);

    _expect_res(lbuf, rbuf, success, op, file, line);
}

void _expect_bool(bool left, bool right,
                   enum _ExpectOp op,
                   const char *file, int line)
{
    int success = 0;

    switch (op) {
    case _expect_op_EQ:
        success = left == right;
        break;
    case _expect_op_NE:
        success = left != right;
        break;
    case _expect_op_LT:
        success = !left && right;
        break;
    case _expect_op_GT:
        success = left && !right;
        break;
    case _expect_op_LTE:
        success = right;
        break;
    case _expect_op_GTE:
        success = left;
        break;
    default:
        fprintf(errbuf, "Unrecognized operator in expect: %d\n", op);
        exit(EXIT_FAILURE);
    }

    char lbuf[30] = {0},
         rbuf[30] = {0};

    sprintf(lbuf, "%s", left ? "true" : "false");
    sprintf(rbuf, "%s", right ? "true" : "false");

    _expect_res(lbuf, rbuf, success, op, file, line);
}

void _expect_squelsh()
{
    squelsh = 1;
}

void _expect_unsquelsh()
{
    squelsh = 0;
}

// wrap exit function to prevent testing program from exit
noreturn void __wrap_exit(int statusCode)
{
    exit_status_code = statusCode;
    if (may_exit_active)
        longjmp(may_exit, 1);
    else
        longjmp(exit_jmp_buf, 1);
}
