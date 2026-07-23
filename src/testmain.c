
#include "testrunner.h"
#include <stdio.h>

#ifdef _WIN32
# include <windows.h>
#endif

int help();

int main(int argc, const char *argv[])
{
#ifdef _WIN32
    // force console to use utf-8
    UINT origCp = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif

    const char *filter = NULL;
    int verbose = 0,
        list = 0,
        res = 0;

    for (int i = 1; i < argc; ++i)
    {
        if (strncmp(argv[i], "-v", 2) == 0 ||
            strncmp(argv[i], "--verbose", 10) == 0
        )
            verbose = 1;
        else if (strncmp(argv[i], "--list", 6) == 0)
            list = 1;
        else if (strncmp(argv[i], "--help", 6) == 0)
            return help();
        else if (strncmp(argv[i], "--filter=", 9) == 0)
            filter = argv[i] + 9;
    }

    test_init(verbose);

    if (list)
        test_list_suites();
    else
        res = test_run_suites(filter);

    test_destroy();

#ifdef _WIN32
    SetConsoleOutputCP(origCp);
#endif

    return res;
}

int help()
{
    printf("A simple test case implementation\n"
           " -v             verbose mode\n"
           " --list          list available tests\n"
           " --filter=...   only run tests matching filter\n"
           " --help         print this help\n");
    return 0;
}
