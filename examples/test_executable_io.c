
#include "testrunner.h"
#include "executable_io.h"

#define STRIMP(value) #value
#define STR(value) STRIMP(value)

#define MAX_IO_ITEMS 100
static const char executable[] = STR(EXECUTABLE);

static struct IOSession session = {0};
static struct IOItem io[MAX_IO_ITEMS];

TEST_SETUP(exec_io)

TEST_SETUP_FN(exec_io)
{
    iosession_init(&session);
    ioitem_init_array(io, MAX_IO_ITEMS);
}

TEST_TEARDOWN_FN(exec_io)
{
    iosession_free(&session);
}

TEST(exec_io, one_res_series, "Should test executable with one resistor")
{
    const size_t n_items = 9;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "50");
    ioitem_cat(&io[3], STDIN_FILENO, "S");
    ioitem_cat(&io[5], STDIN_FILENO, "1");
    ioitem_cat(&io[7], STDIN_FILENO, "330");
    io[8].n_newlines[STDOUT_FILENO] = 6;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Ersättningsresistans:\n330.0 ohm\n"
                                         "Effekt:\n7.58 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie.\n330\n");
}

TEST(exec_io, one_res_parallel, "Should test executable with one resistor parallell")
{
    const size_t n_items = 9;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "50");
    ioitem_cat(&io[3], STDIN_FILENO, "P");
    ioitem_cat(&io[5], STDIN_FILENO, "1");
    ioitem_cat(&io[7], STDIN_FILENO, "330");
    io[8].n_newlines[STDOUT_FILENO] = 6;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Ersättningsresistans:\n330.0 ohm\n"
                                         "Effekt:\n7.58 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie.\n330\n");
}

TEST(exec_io, two_res_series, "Should test executable with two resistors S")
{
    const size_t n_items = 11;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "50");
    ioitem_cat(&io[3], STDIN_FILENO, "S");
    ioitem_cat(&io[5], STDIN_FILENO, "2");
    ioitem_cat(&io[7], STDIN_FILENO, "330");
    ioitem_cat(&io[9], STDIN_FILENO, "270");
    io[10].n_newlines[STDOUT_FILENO] = 6;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Komponent 2 i ohm: ");
    expectEQ(io[10].value[STDOUT_FILENO], "Ersättningsresistans:\n600.0 ohm\n"
                                         "Effekt:\n4.17 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie."
                                         "\n330\n270\n");
}

TEST(exec_io, two_res_parallel, "Should test executable with two resistors P")
{
    const size_t n_items = 11;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "50");
    ioitem_cat(&io[3], STDIN_FILENO, "P");
    ioitem_cat(&io[5], STDIN_FILENO, "2");
    ioitem_cat(&io[7], STDIN_FILENO, "330");
    ioitem_cat(&io[9], STDIN_FILENO, "270");
    io[10].n_newlines[STDOUT_FILENO] = 7;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Komponent 2 i ohm: ");
    expectEQ(io[10].value[STDOUT_FILENO], "Ersättningsresistans:\n148.5 ohm\n"
                                         "Effekt:\n16.84 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie."
                                         "\n120\n27\n1.5\n");
}

TEST(exec_io, three_res_series, "Should test executable with three resistors S")
{
    const size_t n_items = 13;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "50");
    ioitem_cat(&io[3], STDIN_FILENO, "S");
    ioitem_cat(&io[5], STDIN_FILENO, "3");
    ioitem_cat(&io[7], STDIN_FILENO, "300");
    ioitem_cat(&io[9], STDIN_FILENO, "500");
    ioitem_cat(&io[11], STDIN_FILENO, "598");
    io[12].n_newlines[STDOUT_FILENO] = 8;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Komponent 2 i ohm: ");
    expectEQ(io[10].value[STDOUT_FILENO], "Komponent 3 i ohm: ");
    expectEQ(io[12].value[STDOUT_FILENO], "Ersättningsresistans:\n1398.0 ohm\n"
                                         "Effekt:\n1.79 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie."
                                         "\n1200\n180\n18\n");
}

TEST(exec_io, three_res_parallel, "Should test executable with three resistors P")
{
    const size_t n_items = 13;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "50");
    ioitem_cat(&io[3], STDIN_FILENO, "P");
    ioitem_cat(&io[5], STDIN_FILENO, "3");
    ioitem_cat(&io[7], STDIN_FILENO, "300");
    ioitem_cat(&io[9], STDIN_FILENO, "500");
    ioitem_cat(&io[11], STDIN_FILENO, "598");
    io[12].n_newlines[STDOUT_FILENO] = 8;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Komponent 2 i ohm: ");
    expectEQ(io[10].value[STDOUT_FILENO], "Komponent 3 i ohm: ");
    expectEQ(io[12].value[STDOUT_FILENO], "Ersättningsresistans:\n142.7 ohm\n"
                                         "Effekt:\n17.51 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie."
                                         "\n120\n18\n4.7\n");
}

// ----------------------------------------------------------------
// test bad input from here on

TEST(exec_io, one_res_neg_vlus, "Should test executable with negative lower bound")
{
    const size_t n_items = 17;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "-0.1");
    io[2].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[3], STDIN_FILENO, "0");
    ioitem_cat(&io[5], STDIN_FILENO, "f");
    io[6].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[7], STDIN_FILENO, "S");
    ioitem_cat(&io[9], STDIN_FILENO, "-1");
    io[10].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[11], STDIN_FILENO, "1");
    ioitem_cat(&io[13], STDIN_FILENO, "-330");
    io[14].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[15], STDIN_FILENO, "0.01");
    io[16].n_newlines[STDOUT_FILENO] = 6;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtet mellan: 0 - 1e+06\n"
                                         "Ange spänningskälla i V: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtna värden [S P]\n"
                                         "Ange koppling [S | P]: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[10].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtet mellan: 1 - 100\n"
                                          "Antal komponenter: ");
    expectEQ(io[12].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[14].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtet mellan: 0.01 - 1e+07\n"
                                          "Komponent 1 i ohm: ");
    expectEQ(io[16].value[STDOUT_FILENO], "Ersättningsresistans:\n0.0 ohm\n"
                                         "Effekt:\n0.00 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie.\n0.01\n");
}

TEST(exec_io, one_res_upper_bounds, "Should test executable with above and upper bound")
{
    const size_t n_items = 17;
    iosession_add_array(&session, io, n_items);

    ioitem_cat(&io[1], STDIN_FILENO, "1.1e+06");
    io[2].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[3], STDIN_FILENO, "1e+06");
    ioitem_cat(&io[5], STDIN_FILENO, "s");
    io[6].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[7], STDIN_FILENO, "S");
    ioitem_cat(&io[9], STDIN_FILENO, "101");
    io[10].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[11], STDIN_FILENO, "1");
    ioitem_cat(&io[13], STDIN_FILENO, "1.1e+07");
    io[14].n_newlines[STDOUT_FILENO] = 1;
    ioitem_cat(&io[15], STDIN_FILENO, "1e+07");
    io[16].n_newlines[STDOUT_FILENO] = 6;

    int res = ioexcutable_run(executable, &session);
    expectNE(res, 0);
    expectEQ(session.aborted, 0);
    expectEQ(session.exit_code, 0);
    expectEQ(io[0].value[STDOUT_FILENO], "Ange spänningskälla i V: ");
    expectEQ(io[2].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtet mellan: 0 - 1e+06\n"
                                         "Ange spänningskälla i V: ");
    expectEQ(io[4].value[STDOUT_FILENO], "Ange koppling [S | P]: ");
    expectEQ(io[6].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtna värden [S P]\n"
                                         "Ange koppling [S | P]: ");
    expectEQ(io[8].value[STDOUT_FILENO], "Antal komponenter: ");
    expectEQ(io[10].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtet mellan: 1 - 100\n"
                                          "Antal komponenter: ");
    expectEQ(io[12].value[STDOUT_FILENO], "Komponent 1 i ohm: ");
    expectEQ(io[14].value[STDOUT_FILENO], "Fel input, försök igen! Tillåtet mellan: 0.01 - 1e+07\n"
                                          "Komponent 1 i ohm: ");
    expectEQ(io[16].value[STDOUT_FILENO], "Ersättningsresistans:\n10000000.0 ohm\n"
                                         "Effekt:\n100000.00 W\n"
                                         "Ersättningsresistanser i "
                                         "E12 serien kopplade i serie.\n1e+07\n");
}
