/**
 * Umeå universitet
 * Course: Linux som utvecklingsmiljö 2
 * Author: Fredrik Johansson frjo2321@student.umu.se
 * Assignment: Test
 * Date: 2026-04-27
 */
#include <features.h>
#include <signal.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <sys/wait.h>
#include <poll.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "executable_io.h"

#define MAX_RESPONSE_LEN 4096
#define NUM_PIPES 3
#define CHILD_PROCESS 0

#define READ_FD 0
#define WRITE_FD 1
#define READ_TIMEOUT_MS 500

#define CHILD_READ_FD (pipes[STDOUT_FILENO][READ_FD])
#define CHILD_WRITE_FD (pipes[STDIN_FILENO][WRITE_FD])
#define CHILD_ERROR_FD (pipes[STDERR_FILENO][WRITE_FD])
#define PARENT_READ_FD (pipes[STDIN_FILENO][READ_FD])
#define PARENT_WRITE_FD (pipes[STDOUT_FILENO][WRITE_FD])
#define PARENT_ERROR_READ_FD (pipes[STDERR_FILENO][READ_FD])

/// @brief How long a testing session should wait before timeout.
static time_t timeout_seconds = 3;
/// @brief The current running session
static struct IOSession *current_session = NULL;
/// @brief Pipes to communicate with executable
static int pipes[NUM_PIPES][2] = {0};
/// @brief The pid of child process, the tested executable.
static int child_pid = -1;

/**
 * Timer callback handler, kills an executable if it hangs.
 */
static void timer_sig_handler(int signum, siginfo_t *info, void *context)
{
    if (child_pid > 0) {
        kill(child_pid, SIGKILL);
        current_session->aborted = 1;
        fprintf(stderr, "Killing stale child process with pid: %d\n",
                child_pid);
    }
}

/**
 * Start a timeout timer to kill a blocked testing session
 * @param sigact A sigaction struct
 * @param sigevt A sigevent struct
 * @param alarm_time A timer spec when to timeout
 * @param timeout_timer A timer to use
 * @return Zero on failure
 */
static int start_timeout_timer(
    struct sigaction *sigact, struct sigevent *sigevt,
    struct itimerspec *alarm_time, timer_t *timeout_timer)
{
    sigact->sa_sigaction = timer_sig_handler;
    sigact->sa_flags = SA_SIGINFO;
    sigemptyset(&sigact->sa_mask);
    if (sigaction(SIGRTMIN+0, sigact, NULL))
        return 0;

    sigevt->sigev_notify = SIGEV_SIGNAL;
    sigevt->sigev_signo = SIGRTMIN+0;
    sigevt->sigev_value.sival_ptr = NULL;
    if (timer_create(CLOCK_REALTIME, sigevt, timeout_timer))
        return 0;

    alarm_time->it_value.tv_sec = timeout_seconds;
    alarm_time->it_value.tv_nsec = 0L;
    alarm_time->it_interval.tv_sec = 0L;
    alarm_time->it_interval.tv_nsec = 0L;
    if (timer_settime(*timeout_timer, 0, alarm_time, NULL))
        return 0;

    return 1;
}

/**
 * Handle reads from pipes when poll says it has something.
 * @param fdtab The poll data tab
 * @param item The currently used IOItem, get the response.
 * @return -1 if hangup
 *          0 if read succeeded
 *          1 is read succeeded but item expects more newlines
 */
static int handle_poll_data(struct pollfd *fdtab, struct IOItem *item)
{
    char buf[MAX_RESPONSE_LEN];
    int res = 0,
        has_read = 0;
    size_t newlines = 0;

    for (size_t i = 0; i < 2; ++i) {
        if (fdtab[i].revents & POLLIN) {
            has_read = 1;
            int pos = read(fdtab[i].fd, buf, sizeof(buf)-1);
            buf[pos] = '\0';
            ioitem_cat(item, i+1, buf);

            for (char *p = buf; *p != '\0'; ++p)
                if (*p == '\n') newlines++;
            if (item->n_newlines[i+1] > newlines) {
                item->n_newlines[i+1] -= newlines;
                res = 1; // Retry
            }
        }
    }

    if (!has_read &&
        (fdtab[0].revents & POLLHUP || fdtab[1].revents & POLLHUP))
    {
        fprintf(stderr, "Executable hang up, probably crashed or not found.\n");
        return -1;
    }

    return res;
}

/**
 * Runs the IOSession after fork succeeded.
 * Sends data to executable if we have values in item->value[0]
 * Receives data from executable if that is expected.
 * @return 0 on error, 1 otherwise
 */
static int run_session()
{
    // poll on these filedesc.
    struct pollfd fdtab[] = {
        {.fd=PARENT_READ_FD, .events=POLLIN|POLLHUP, .revents=0},
        {.fd=PARENT_ERROR_READ_FD, .events=POLLIN|POLLHUP, .revents=0}
    };
    const size_t nfds = sizeof(fdtab) / sizeof(fdtab[0]);

    FILE *parent_write = fdopen(PARENT_WRITE_FD, "w");

    for (size_t i = 0L; i < current_session->n_items; ++i) {
        struct IOItem *item = current_session->items[i];
        assert(item != NULL);
        if (item->value[STDIN_FILENO] != NULL) {
            if (item->value[STDIN_FILENO][item->length[STDIN_FILENO]-1] != '\n')
                ioitem_cat(item, STDIN_FILENO, "\n");
            if (EOF == fprintf(parent_write, "%s", item->value[STDIN_FILENO]) ||
                EOF == fflush(parent_write)
            ) {
                fprintf(stderr, "Failed to send to stdin of executable\n");
                return 0;
            }
        } else {
            // wait for executable stdout or stderr
            int retpoll = poll(fdtab, nfds, READ_TIMEOUT_MS);
            if (retpoll > 0) { // has data
                int res = handle_poll_data(fdtab, item);
                if (res > 0)
                    --i; // retry
                else if (res < 0)
                    return 0; // failed

            } else if (retpoll == 0) { // timeout
                fprintf(stderr, "Timeout waiting for a response\n");
                return 0;
            } else { // error
                fprintf(stderr, "Error while waiting for response %s\n",
                        strerror(errno));
                return 0;
            }
        }
    }

    fclose(parent_write);

    return 1;
}

/**
 * Create pipes to use as stdin,stdout,stderr filedesc after fork.
 * @return 0 on error, 1 otherwise
 */
static int create_pipes()
{
    for (int i = 0; i < NUM_PIPES; ++i) {
        if (pipe(pipes[i]) != 0)
            return 0;
    }

    return 1;
}

/**
 * Makes sure all pipes are closed.
 */
static void close_pipes()
{
    for (int i = 0; i < NUM_PIPES; ++i) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

/**
 * Used from child process:
 * Move up in dir chain if executable has '../' in front
 * Changes ppath
 * @param ppath The executable path.
 */
static void change_rel_dir(const char **ppath)
{
    int cnt = 0;
    // trim white space
    while (*ppath[0] <= ' ')
        (*ppath)++;

    while ((*ppath)[0] == '.' && (*ppath)[1] == '.' && (*ppath)[2] == '/') {
        *ppath += 3;
        chdir("../");
        cnt++;
    }
    // backup to get ./
    if (cnt)
        *ppath -= 2;
}

/**
 * Used from child process:
 * Initialize a argv array to use for execv
 * argv values in session is copied to argv here.
 * @param executable Path to the executable.
 * @param argv An array buffer to put argv in.
 */
static void init_argv(const char *executable, const char *argv[])
{
    const char *arg0 = strrchr(executable, '/');
    size_t idx = 0L;
    argv[idx++] = arg0 ? ++arg0 : executable;

    for (const char **arg = current_session->args; arg != NULL; ++arg)
        argv[idx++] = *arg;

    argv[idx++] = NULL;

    assert(idx < 1024);
}

/**
 * Used from child process:
 * Handles the redirection if stdin, stdout, stderr for child process.
 */
static void redirect_std_fds()
{
    if (dup2(CHILD_READ_FD, STDIN_FILENO) < 0 ||
        dup2(CHILD_WRITE_FD, STDOUT_FILENO) < 0 ||
        dup2(CHILD_ERROR_FD, STDERR_FILENO) < 0)
    {
        fprintf(stderr, "Failed to redirect stdout, stderr, stdin\n");
        exit(EXIT_FAILURE);
    }

    close_pipes();

    setbuf(stdout, NULL);
    setbuf(stderr, NULL);
}

/**
 * Waits for child process to finish.
 * Blocks testrunner so that we only handle one session at a time.
 * Also store exitcode in session->exit.
 */
static void wait_for_child_exit()
{
    assert(child_pid > 0);
    assert(current_session != NULL);
    waitpid(child_pid, &current_session->exit_code, 0);
}

/**
 * Handles the forking process and initiates the session execution.
 * @param executable Path to the executable to test.
 * @return 0 on error, 1 for success
 */
static int fork_and_exec(const char *executable)
{
    int ret = 1;
    if (!create_pipes())
        return 0;

    child_pid = fork();
    if (child_pid == CHILD_PROCESS) {
        const char *argv[1024];
        change_rel_dir(&executable);
        init_argv(executable, argv);
        redirect_std_fds();

        // if we reach beyond this point, execv failed
        if (-1 == execv(executable, (char *const*)argv)) {
            fprintf(stderr, "Failed to execute %s, reason: %s\n",
                    executable, strerror(errno));
            exit(EXIT_FAILURE);
        }
    } else if (child_pid > CHILD_PROCESS) {
        close(CHILD_READ_FD);
        close(CHILD_WRITE_FD);
        close(CHILD_ERROR_FD);

        usleep(100000);

        if (!run_session())
            ret = 0;

        wait_for_child_exit();
    } else {
        fprintf(stderr, "Failed to fork child process: reason: %s\n",
                strerror(errno));
        ret = 0;
    }

    close_pipes();
    child_pid = -1;
    return ret;
}

// -----------------------------------------------------------------------
// publicly exposed functions

/**
 * Initialize a new IOItem
 * @param item The item to initialize
 */
void ioitem_init(struct IOItem *item)
{
    assert(item != NULL);
    memset(item, 0, sizeof(*item));
}

/**
 * Initialize an array of IOItems
 * @param items The array of IOItems to initialize
 * @param n_items The number of items in array
 */
void ioitem_init_array(struct IOItem *items, size_t n_items)
{
    for (size_t i = 0; i < n_items; ++i)
        ioitem_init(&items[i]);
}

/**
 * Add a new value to a new IOItem, value is copied to a heap value
 * @param item The item to set the string value to.
 * @param fd The file descriptor 0=stdin, 1=stdout, 2=stderr
 * @param value The string value to copy
 */
void ioitem_cat(struct IOItem *item, int fd, const char *value)
{
    size_t len = strlen(value);
    if (item->length[fd] + len >= item->size[fd]) {
        // grow
        const char *old = item->value[fd];
        item->size[fd] = (item->length[fd] + len) * 2;
        char *grown = (char*)calloc(item->size[fd], sizeof(char));
        if (!grown) {
            fprintf(stderr, "Failed to allocate memory\n");
            exit(EXIT_FAILURE);
        }
        if (old) {
            strncat(grown, old, item->length[fd]);
            free((char*)old);
        }
        item->value[fd] = grown;
    }

    item->length[fd] += len;
    strncat((char*)item->value[fd], value, len);
}

/**
 * Free heap allocated data from a IOItem
 * @param item The item to free.
 */
void ioitem_free(struct IOItem *item)
{
    assert(item != NULL);
    for (size_t i = 0; i < 3; ++i) {
        free((void*)item->value[i]);
        item->value[i] = NULL;
    }
}

/**
 * Initialize a new IOSession
 * @param session The session object to initialize
 */
void iosession_init(struct IOSession *session)
{
    assert(session != NULL);
    session->aborted = 0;
    session->current = 0;
    session->exit_code = 0;
    session->size = 0;
    session->n_items = 0;
    session->items = NULL;
    session->args = NULL;
}

/**
 * Add a IOItem to a session
 * @param session The session object to set
 * @param items The IOItem to add
 */
void iosession_add(struct IOSession *session, struct IOItem* item)
{
    assert(item != NULL);
    assert(session != NULL);

    if (session->n_items == session->size) {
        // grow
        struct IOItem **old = session->items;
        size_t old_size = session->size;
        session->size += 1 + session->size*2;
        session->items = (struct IOItem**)calloc(session->size, sizeof(*item));
        if (old) {
            for (size_t i =  0; i < old_size; ++i)
                session->items[i] = old[i];
            free(old);
        }
    }

    session->items[session->n_items++] = item;
}

/**
 * Add a complete array to  session
 * @param session The IOSession to add items to
 * @param items An array with items to add
 * @param n_items How many items in array
 */
void iosession_add_array(struct IOSession *session,
                         struct IOItem *items,
                         size_t n_items)
{
    for (size_t i = 0; i < n_items; ++i)
        iosession_add(session, &items[i]);
}

/**
 * Free any heap allocated values associated with this session.
 * @param session The session to free.
 */
void iosession_free(struct IOSession *session)
{
    assert(session != NULL);
    for (size_t i = 0; i < session->n_items; ++i) {
        ioitem_free(session->items[i]);
    }
}

/**
 * Change default timeout seconds for a testing session
 * @param seconds How many seconds to wait before timeout
 */
void iotester_timeout_secs(time_t seconds)
{
    timeout_seconds = seconds;
}

/**
 * Run a IO tester session
 * @param executable Path to the executable to test
 * @param session IOSession with values used as input/output
 * @return Zero on failure
 */
int ioexcutable_run(const char *executable, struct IOSession *session)
{
    assert(executable != NULL);
    assert(session != NULL);

    // setup timer, create value structs here on stack
    timer_t timeout_timer;
    struct sigaction sigact;
    struct sigevent sigevt = {0};
    struct itimerspec alarm_time = {0};
    if (timeout_seconds > -1 &&
        !start_timeout_timer(&sigact, &sigevt, &alarm_time, &timeout_timer)
    )
        fprintf(stderr, "Failed to create timeout timer\n");

    current_session = session;
    fork_and_exec(executable);

    if (timeout_seconds > -1)
        timer_delete(timeout_timer);
    current_session = NULL;

    return 1;
}