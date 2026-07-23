#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>

#include "testrunner.h"
#include "stdio_helpers.h"

const char *files[3] = {0};
FILE *fds[3] = { NULL };

char *test_output_line(int fno, char *buf, size_t buf_sz)
{
    assert(fds[fno]);
    fflush(fno == 1 ? stdout : stderr);
    char *res = fgets(buf, buf_sz, fds[fno]);

    // must have read something
    expectNE((uint64_t)res, (uint64_t)NULL);
    return res;
}

void test_expect_output_line(int fno, const char *expect_str)
{
    char buf[2048] = {0};
    test_output_line(fno, buf, sizeof(buf)-1);
    expectEQ(buf, expect_str);
}

void test_write_stdin(const char *input)
{
    assert(fds[STDIN_FILENO]);
    fputs(input, fds[STDIN_FILENO]);
    fflush(fds[STDIN_FILENO]);
}

void test_setup_redir_stdio()
{
    files[STDIN_FILENO]  = test_redirect(STDIN_FILENO);
    files[STDOUT_FILENO] = test_redirect(STDOUT_FILENO);
    files[STDERR_FILENO] = test_redirect(STDERR_FILENO);
    fds[STDIN_FILENO]    = fopen(files[STDIN_FILENO], "w+");
    fds[STDOUT_FILENO]   = fopen(files[STDOUT_FILENO], "r+");
    fds[STDERR_FILENO]   = fopen(files[STDERR_FILENO], "r+");
}

void test_restore_redir_stdio()
{
    fflush(stdin);
    fflush(stdout);
    fflush(stderr);
    fclose(fds[STDIN_FILENO]);
    fclose(fds[STDOUT_FILENO]);
    fclose(fds[STDERR_FILENO]);
    fds[STDIN_FILENO] = fds[STDOUT_FILENO] = fds[STDERR_FILENO] = NULL;

    test_restore_redirect(STDERR_FILENO);
    test_restore_redirect(STDOUT_FILENO);
    test_restore_redirect(STDIN_FILENO);
}