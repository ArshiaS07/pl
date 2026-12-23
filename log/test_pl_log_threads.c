/**
 * @file  test_pl_log_threads.c
 * @brief pl_log from several threads, with an output that refuses lines: every message is either
 *        contained completely in the log or in the number of lost lines.
 *
 * Under ThreadSanitizer (the host-tsan preset) an access without the lock is reported as a data
 * race. Host only: POSIX threads.
 */
#define PL_LOG_MODULE "thread"
#include "pl_log.h"

#include "pl_check.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

enum { THREADS = 4, MESSAGES = 20000 };

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

/* Accessed with the lock held, or after all threads were joined. */
static unsigned long next[THREADS]; /* smallest permitted number of the next message */
static unsigned long received;
static unsigned long reports;
static unsigned long reported;
static unsigned long wrong;
static unsigned      calls;
static bool          accept_all;

static bool output(void *ctx, const char *line, size_t len)
{
    static const char message[] = "I thread: ";
    static const char report[] = "W log: ";
    char              text[PL_LOG_LINE_SIZE];
    char             *end = NULL;

    (void)ctx;
    ++calls;
    if (!accept_all && calls / 16u % 3u == 0u) {
        return false;
    }
    memcpy(text, line, len);
    text[len - 1u] = '\0';
    if (strncmp(text, report, sizeof report - 1u) == 0) {
        ++reports;
        reported += strtoul(text + sizeof report - 1u, &end, 10);
        wrong += strcmp(end, " lines lost") != 0;
        return true;
    }
    if (strncmp(text, message, sizeof message - 1u) != 0) {
        ++wrong;
        return true;
    }

    const unsigned long thread = strtoul(text + sizeof message - 1u, &end, 10);
    const unsigned long number = strtoul(end, &end, 10);

    if (thread >= THREADS || number < next[thread] || strcmp(end, " end") != 0) {
        ++wrong;
        return true;
    }
    next[thread] = number + 1u;
    ++received;
    return true;
}

static uint32_t lock(void *ctx)
{
    (void)ctx;
    (void)pthread_mutex_lock(&mutex);
    return 0u;
}

static void unlock(void *ctx, uint32_t state)
{
    (void)ctx;
    (void)state;
    (void)pthread_mutex_unlock(&mutex);
}

static void *run(void *arg)
{
    const int thread = *(const int *)arg;

    for (int i = 0; i < MESSAGES; ++i) {
        PL_LOG_INFO("%d %d end", thread, i);
    }
    return NULL;
}

int main(void)
{
    pthread_t      threads[THREADS];
    int            numbers[THREADS];
    pl_log_stats_t stats;

    pl_log_init(&(pl_log_config_t){.output = output, .lock = lock, .unlock = unlock});
    for (int i = 0; i < THREADS; ++i) {
        numbers[i] = i;
        if (pthread_create(&threads[i], NULL, run, &numbers[i]) != 0) {
            (void)fputs("pthread_create failed\n", stderr);
            return 1;
        }
    }
    for (int i = 0; i < THREADS; ++i) {
        PL_CHECK_EQ(pthread_join(threads[i], NULL), 0);
    }
    /* Reports the last lost lines. */
    accept_all = true;
    next[0] = 0u;
    PL_LOG_INFO("0 0 end");

    pl_log_stats(&stats);
    PL_CHECK_EQ(wrong, 0u);
    PL_CHECK_EQ(stats.lines, received + reports);
    PL_CHECK_EQ(stats.lost, reported);
    PL_CHECK_EQ(received + reported, (unsigned long)THREADS * MESSAGES + 1u);
    PL_CHECK(reported > 0u);
    return PL_CHECK_RESULT();
}
