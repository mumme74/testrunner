#ifndef STDIO_HELPERS_H
#define STDIO_HELPERS_H

#include <stdio.h>

extern const char *files[3];
extern FILE *fds[3];

/**
 * Test read a line from fno into buf.
 * @param fno The Fileno to read from (STDOUT/STDERR).
 * @param buf The buffer to read into.
 * @param buf_sz How big the buffer is.
 * @return Pointer to read line or NULL if failure.
 */
char *test_output_line(int fno, char *buf, size_t buf_sz);

/**
 * Test that stdio got expected_str as next line
 * after a tested function has finished.
 * @param fno The fileno to test (STDOUT, STDERR).
 * @param expect_str The string to match line against.
 */
void test_expect_output_line(int fno, const char *expect_str);

/**
 * Give this input to stdin before testing a function.
 */
void test_write_stdin(const char *input);

/**
 * Start a redirect stdio session
 */
void test_setup_redir_stdio();

/**
 * Restore from a redirect stdio session
 */
void test_restore_redir_stdio();

#endif // STDIO_HELPERS_H
