
#ifndef TESTRUNNER_H
#define TESTRUNNER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#ifdef _WIN32
# include <Windows.h>
# define fileno _fileno
# define read _read
# define fdopen _fdopen
#else
# include <unistd.h>
#endif

#define MAX_TEST_SUITES 1000
#define MAX_TEST_FUNCS  20000

#define _TEST_CONCAT_(a, b) a##b
#define _TEST_CONCAT(a, b) _TEST_CONCAT_(a, b)

// run initializer code, execute before main
// snippet from https://gist.github.com/tenmyo/dde01e838cdaf14c8353fbad03ab9bc8
#ifdef __cplusplus
    #define INITIALIZER(f) \
        static void f(void); \
        struct f##_t_ { f##_t_(void) { f(); } }; static f##_t_ f##_; \
        static void f(void)
#elif defined(_MSC_VER)
    #pragma section(".CRT$XCU",read)
    #define INITIALIZER2_(f,p) \
        static void f(void); \
        __declspec(allocate(".CRT$XCU")) void (*f##_)(void) = f; \
        __pragma(comment(linker,"/include:" p #f "_")) \
        static void f(void)
    #ifdef _WIN64
        #define INITIALIZER(f) INITIALIZER2_(f,"")
    #else
        #define INITIALIZER(f) INITIALIZER2_(f,"_")
    #endif
#else // GCC, CLANG
    #define INITIALIZER(f) \
        static void f(void) __attribute__((constructor)); \
        static void f(void)
#endif

/// @brief The test function type
typedef void (*TestFnType)();
typedef void (*TestSetUp)();
typedef void (*TestTearDown)();
typedef void (*TestSuiteSetUp)();
typedef void (*TestSuiteTearDown)();

// registers initializer code, execute at test startup
// next attempt to implement a initializing code
// Was using gcc __attribute__((constructor)) directly
// but it ran in the wrong order for windows.
extern int _test_suite_cnt;
extern TestSetUp _test_suites[MAX_TEST_SUITES];
extern int _test_func_cnt;
extern TestFnType _test_funcs[MAX_TEST_FUNCS];

// forward declarations
typedef struct TestFn TestFn;
typedef struct TestSuite TestSuite;


/// @brief The object that hold a single test function
struct TestFn {
    TestFnType fn;           // The function to execute
    const char *name,        // The test name
               *description; // A description of the test
    TestFn *next;            // a pointer to the next test function,
                             // forms a linked list.
};

/// @brief Each test function is attached to a test suite.
struct TestSuite {
    const char *name, // The suite name
               *file;  // The filenme where test is located
    int fail_cnt,      // How many failures there where
        success_cnt,   // How many successful there where
        run_cnt;       // How many runs there where
    TestSetUp setUp;   // The setUp function, runs before each testFn
    TestTearDown tearDown; // The tearDown function, runs after each testFn
    TestSuiteSetUp suiteSetUp; // called first when entering suite
    TestSuiteTearDown suiteTearDown; // called when exiting suite
    void *data;         // optional data to store intermediate data between tests

    TestFn *first_test;    // The first testFn, implements a linked list.
    TestFn *last_test;     // The last testFn registered to this suite
    size_t test_cnt;       // How many tests are registered to this suite
    TestSuite *next_suite; // The next suite in the linked list chain
};

// ---------------------------------------------------------------
// function declarations

// global
/// @brief initialize the test system
/// @param verbose Whether it should be verbose
void test_init(int verbose);

/// @brief Free resources from the test system, call before exiting
void test_destroy();

/// @brief Unregister a testsuite from testing system
/// @param suite Thesuite to remove
/// @return 1 if successful
int test_unregister_suite(TestSuite *suite);

/// @brief Get the currently running suite
/// @return The current suite
TestSuite* test_current_suite();

/// @brief Get the current TestFn
/// @return The TestFn that is currently executing
const TestFn* test_current_test_fn();

/// @brief How many suites registered
/// @return The suites count
size_t test_suites_cnt();

/// @brief Run all suites, filter in or leave as NULL to run all
/// @param filter Filter in or NULL which runs all tests
/// @return If all succeeds, we return 0
int test_run_suites(const char *filter);

/// @brief Redirect stdout
/// @param fno The file descriptor to redirect
/// @return The filename to read from
const char* test_redirect(int fno);

/// @brief Restore a redirected output
/// @param the file descriptor to restore
void test_restore_redirect(int fno);

/// @brief List all suites and their test functions
void test_list_suites();

// ------------------------------------------------
// test function

/// @brief Initialize A TestFn
/// @param test_fn The testFn object to initialize
/// @param fn The function pointer to execute
/// @param name The name of this test
/// @param description A short string describing the test
void test_fn_init(TestFn *test_fn, TestFnType fn,
                  const char *name, const char *description);

// ------------------------------------------------
// test suite

/// @brief Initialize a test suite
/// @param suite The testsuite to initialize
/// @param name The name of this suite
/// @param file The file it is created at
void test_suite_init(TestSuite *suite, const char *name, const char *file);

/// @brief Destroy a test suite
/// @param suite The suite to destroy
void test_suite_destroy(TestSuite *suite);

/// @brief Register a test function to this suite
/// @param suite The suite to register it to
/// @param fn The function to execute whn running the test
void test_suite_register_test(TestSuite *suite, TestFn *fn);

/// @brief The name of this test suite
/// @param suite The suite object
/// @return The name of the suite
const char* test_suite_name(const TestSuite *suite);

/// @brief The filename where suite is located
/// @param suite The suite object
/// @return The filename of this suite
const char* test_suite_file(const TestSuite *suite);

/// @brief The failure count
/// @param suite The suite object
/// @return How many failed tests of this suite
int test_suite_fail_cnt(const TestSuite *suite);

/// @brief The success count of this suite
/// @param suite The suite object
/// @return How many successful test of this suite
int test_suite_run_cnt(const TestSuite *suite);

/// @brief The run count of this suite, might not be the same as fail + success
/// @param suite The suite object
/// @return How many tests have actually run
int test_suite_success_cnt(const TestSuite *suite);

/// @brief Run tests matching filter
/// @param suite The TestSuite to run
/// @param filter Filter in string matching beginning of name or NULL
void test_suite_run_tests(TestSuite *suite, const char *filter);

/// @brief Call wrapped code that may exit as one one path.
///        We can later call expectExit(status_code)
/// @param fn The function containing codepath that exits.
void test_run_exitable_code(TestFnType fn);

#define INITIALIZER_SUITE(initfn) \
    static void initfn(); \
    INITIALIZER(pre_##initfn) { \
        _test_suites[_test_suite_cnt++] = initfn; \
    } \
    void initfn()

#define INITIALIZER_FN(initfn) \
    static void initfn(); \
    INITIALIZER(pre_##initfn) { \
        _test_funcs[_test_func_cnt++] = initfn; \
    } \
    void initfn()

#define TEST_SETUP(suite) \
    static TestSuite suite; \
    INITIALIZER_SUITE(init_fn_##suite) { \
        test_suite_init(&(suite), #suite, __FILE__); \
    }

#define TEST_ADD_DATA(suite, dataobj) \
    INITIALIZER_FN(add_data_##suite) { \
        suite.data = (void*)(&dataobj); \
    }

#define TEST(suite, fn, description) \
    static void _TEST_CONCAT(suite,fn)(); \
    static TestFn testFN##fn; \
    INITIALIZER_FN(init_##fn) { \
        test_fn_init(&(testFN##fn), _TEST_CONCAT(suite,fn), #fn, description); \
        test_suite_register_test(&(suite), &testFN##fn); \
    } \
    static void _TEST_CONCAT(suite,fn)()

#define TEST_SETUP_FN(suite) \
    static void setUp_##suite(); \
    INITIALIZER_FN(setUp_fn_##suite) { \
        suite.setUp = setUp_##suite; \
    } \
    static void setUp_##suite()

#define TEST_TEARDOWN_FN(suite) \
    static void tearDown_##suite(); \
    INITIALIZER_FN(tearDown_fn_##suite) { \
        suite.tearDown = tearDown_##suite; \
    } \
    static void tearDown_##suite()

#define TEST_SUITE_SETUP_FN(suite) \
    static void suiteSetUp_##suite(); \
    INITIALIZER_FN(suiteSetUp_fn_##suite) { \
        suite.suiteSetUp = suiteSetUp_##suite; \
    } \
    static void suiteSetUp_##suite()

#define TEST_SUITE_TEARDOWN_FN(suite) \
    static void suiteTearDown_##suite(); \
    INITIALIZER_FN(suiteTearDown_fn_##suite) { \
        suite.suiteTearDown = suiteTearDown_##suite; \
    } \
    static void suiteTearDown_##suite()

// ------------------------------------------------------
// expect functions

enum _ExpectOp {
    _expect_op_EQ, _expect_op_NE, _expect_op_LT,
    _expect_op_GT, _expect_op_LTE, _expect_op_GTE,
    _expect_op_CLOSE // for floating points to the 6th decimal
};

void _expect_ulong(uint64_t left, uint64_t right,
                   enum _ExpectOp op,
                   const char *file, int line);
void _expect_long(int64_t left, int64_t right,
                   enum _ExpectOp op,
                   const char *file, int line);
void _expect_char(char left, char right,
                   enum _ExpectOp op,
                   const char *file, int line);
void _expect_dbl(double left, double right,
                   enum _ExpectOp op,
                   const char *file, int line);
void _expect_str(const char *left, const char *right,
                   enum _ExpectOp op,
                   const char *file, int line);
void _expect_ptr(void* left, void* right,
                   enum _ExpectOp op,
                   const char *file, int line);
void _expect_bool(bool left, bool right,
                   enum _ExpectOp op,
                   const char *file, int line);
void _expect_exit(int exit_code, const char *file, int line);

void _expect_squelsh();
void _expect_unsquelsh();

#define _expectByType(left) \
    _Generic((left), \
            char: _expect_char, \
            uint64_t: _expect_ulong, \
            int64_t: _expect_long, \
            uint32_t: _expect_ulong, \
            int32_t: _expect_long, \
            uint16_t: _expect_long, \
            int16_t: _expect_long, \
            uint8_t: _expect_ulong, \
            double: _expect_dbl, \
            float: _expect_dbl, \
            const char*: _expect_str, \
            char*: _expect_str, \
            void*: _expect_ptr, \
            bool: _expect_bool \
        )

// expect almost left == right
#define expectClose(left, right) \
    _expect_dbl((left), (right), _expect_op_CLOSE, __FILE__, __LINE__)

// expect left == right
#define expectEQ(left, right) \
    _expectByType((left))((left), (right), _expect_op_EQ, __FILE__, __LINE__)

// expect left != right
#define expectNE(left, right) \
    _expectByType((left))((left), (right), _expect_op_NE, __FILE__, __LINE__)

// expect left < right
#define expectLT(left, right) \
    _expectByType((left))((left), (right), _expect_op_LT, __FILE__, __LINE__)

// expect left > right
#define expectGT(left, right) \
    _expectByType((left))((left), (right), _expect_op_GT, __FILE__, __LINE__)

// expect left <= right
#define expectLTE(left, right) \
    _expectByType((left))((left), (right), _expect_op_LTE, __FILE__, __LINE__)

// expect left == right
#define expectGTE(left, right) \
    _expectByType((left))((left), (right), _expect_op_GTE, __FILE__, __LINE__)

#define expectExit(exit_code) \
    _expect_exit(exit_code, __FILE__, __LINE__)

#define expectTrue(vlu) \
    _expectByType((vlu))((vlu), true, _expect_op_EQ, __FILE__, __LINE__)

#define expectFalse(vlu) \
    _expectByType((vlu))((vlu), false, _expect_op_EQ, __FILE__, __LINE__)

#endif // TESTRUNNER_H
