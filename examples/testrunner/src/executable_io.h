/**
 * Umeå universitet
 * Course: Linux som utvecklingsmiljö 2
 * Author: Fredrik Johansson frjo2321@student.umu.se
 * Assignment: Test
 * Date: 2026-04-27
 */
#ifndef _IOTESTER_H_
#define _IOTESTER_H_

#include <time.h>


/**
 * One IO such as "10" => to binary
 */
struct IOItem {
    /// @brief Length of string value, stored in value[n]
    size_t length[3];
    /// @brief Allocated size of string value, stdin, stdout and stderr
    size_t size[3];
    /// @brief How many newlines to expect i response.
    size_t n_newlines[3];
    /// @brief The actual string argument.
    const char *value[3];
};

/**
 * A complete session with our binary
 */
struct IOSession {
    /// @brief How many IOItems that are contained within this session.
    size_t n_items;
    /// @brief The capacity of current items array.
    size_t size;
    /// @brief The current index in the conversation.
    size_t current;
    /// @brief The exit code of our binary.
    int exit_code;
    /// @brief Is non zero if session was aborted prematurely,.
    int aborted;
    /// @brief All IOItems associated with this session.
    struct IOItem** items;
    /// @brief Arguments sent as argv to test binary.
    const char** args;
};

/**
 * Initialize a new IOItem
 * @param item The item to initialize
 */
void ioitem_init(struct IOItem *item);

/**
 * Initialize an array of IOItems
 * @param items The array of IOItems to initialize
 * @param n_items The number of items in array
 */
void ioitem_init_array(struct IOItem *items, size_t n_items);

/**
 * Add a new value to a new IOItem, value is copied to a heap value
 * @param item The item to set the string value to.
 * @param fd The file descriptor 0=stdin, 1=stdout, 2=stderr
 * @param value The string value to copy
 */
void ioitem_cat(struct IOItem *item, int fd, const char *value);

/**
 * Free heap allocated data from a IOItem
 * @param item The item to free.
 */
void ioitem_free(struct IOItem *item);

/**
 * Initialize a new IOSession
 * @param session The session object to initialize
 */
void iosession_init(struct IOSession *session);

/**
 * Add a IOItem to session
 * @param session The session object to set
 * @param item The IOItem to add
 */
void iosession_add(struct IOSession *session, struct IOItem* item);

/**
 * Add a complete array to  session
 * @param session The IOSession to add items to
 * @param items An array with items to add
 * @param n_items How many items in array
 */
void iosession_add_array(struct IOSession *session,
                         struct IOItem *items,
                         size_t n_items);

/**
 * Free any heap allocated values associated with this session.
 * @param session The session to free.
 */
void iosession_free(struct IOSession *session);

/**
 * Change default timeout seconds for a testing session
 * @param seconds How many seconds to wait before timeout
 */
void iotester_timeout_secs(time_t seconds);

/**
 * Run a IO tester session
 * @param executable Path to the executable to test
 * @param session IOSession with values used as input/output
 * @return Zero on failure
 */
int ioexcutable_run(const char *executable, struct IOSession *session);

#endif // _IOTESTER_H_
