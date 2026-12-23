/**
 * @file  test_pl_log.c
 * @brief pl_log from one context: format and size of the lines, levels, lost lines, counters and
 *        the use of the lock.
 */
#define PL_LOG_MODULE "test"
#include "pl_log.h"

#include "pl_check.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* 64-bit times are used on all targets. */
static uint64_t now_us;

static char     last[2][PL_LOG_LINE_SIZE + 1]; /* previous and last accepted line */
static size_t   last_len;
static unsigned calls;    /* of the output */
static unsigned capacity; /* lines the output still accepts */
static int      lock_depth;
static unsigned locks;

static bool output(void *ctx, const char *line, size_t len)
{
    PL_CHECK(ctx == &capacity);
    PL_CHECK_EQ(lock_depth, 1);
    PL_CHECK(len >= 1u && len <= PL_LOG_LINE_SIZE);
    ++calls;
    if (capacity == 0u || len < 1u || len > PL_LOG_LINE_SIZE) {
        return false;
    }
    PL_CHECK_EQ(line[len - 1u], '\n');
    --capacity;
    memcpy(last[0], last[1], sizeof last[0]);
    memcpy(last[1], line, len);
    last[1][len] = '\0';
    last_len = len;
    return true;
}

static uint64_t time_us(void *ctx)
{
    PL_CHECK(ctx == &capacity);
    PL_CHECK_EQ(lock_depth, 0);
    return now_us;
}

static uint32_t lock(void *ctx)
{
    PL_CHECK(ctx == &capacity);
    ++lock_depth;
    return ++locks;
}

static void unlock(void *ctx, uint32_t state)
{
    PL_CHECK(ctx == &capacity);
    PL_CHECK_EQ(state, locks);
    --lock_depth;
}

static const pl_log_config_t config = {
    .output = output, .time_us = time_us, .lock = lock, .unlock = unlock, .ctx = &capacity};

static void check_line(const char *line, const char *expected)
{
    PL_CHECK(strcmp(line, expected) == 0);
    if (strcmp(line, expected) != 0) {
        (void)fprintf(stderr, "    actual:   %s    expected: %s", line, expected);
    }
}

/* Differences of the counters since the previous call. */
static pl_log_stats_t stats_delta(void)
{
    static pl_log_stats_t before;
    pl_log_stats_t        now;
    pl_log_stats_t        delta;

    pl_log_stats(&now);
    delta.lines = now.lines - before.lines;
    delta.lost = now.lost - before.lost;
    delta.truncated = now.truncated - before.truncated;
    before = now;
    return delta;
}

/* Checks the differences since the previous check. */
#define CHECK_STATS(expected_lines, expected_lost, expected_truncated)                             \
    do {                                                                                           \
        const pl_log_stats_t delta_ = stats_delta();                                               \
        PL_CHECK_EQ(delta_.lines, expected_lines);                                                 \
        PL_CHECK_EQ(delta_.lost, expected_lost);                                                   \
        PL_CHECK_EQ(delta_.truncated, expected_truncated);                                         \
    } while (0)

/* Lines before the initialization are counted and reported afterwards. */
static void test_before_init(void)
{
    PL_LOG_ERROR("one");
    PL_LOG_ERROR("two");
    CHECK_STATS(0u, 2u, 0u);

    pl_log_init(&config);
    capacity = 2u;
    now_us = 5u;
    PL_LOG_INFO("three");
    check_line(last[0], "0.000005 W log: 2 lines lost\n");
    check_line(last[1], "0.000005 I test: three\n");
    CHECK_STATS(2u, 0u, 0u);
}

static void test_format(void)
{
    capacity = 100u;
    now_us = 12345678u;
    PL_LOG_ERROR("text");
    check_line(last[1], "12.345678 E test: text\n");
    PL_LOG_WARNING("%d%%, 0x%04x, %s", -12, 0x2Fu, "abc");
    check_line(last[1], "12.345678 W test: -12%, 0x002f, abc\n");
    PL_LOG_INFO("%" PRIu32 " %ld", UINT32_MAX, -2147483647L);
    check_line(last[1], "12.345678 I test: 4294967295 -2147483647\n");
    PL_LOG_INFO("%s", "");
    check_line(last[1], "12.345678 I test: \n");

    /* 2^32 us and the largest number of seconds */
    now_us = 4294967296u;
    PL_LOG_INFO("a");
    check_line(last[1], "4294.967296 I test: a\n");
    now_us = 4294967295000001u;
    PL_LOG_INFO("b");
    check_line(last[1], "4294967295.000001 I test: b\n");
    CHECK_STATS(6u, 0u, 0u);

    /* No time */
    pl_log_config_t c = config;
    c.time_us = NULL;
    pl_log_init(&c);
    PL_LOG_INFO("c");
    check_line(last[1], "I test: c\n");
    pl_log_init(&config);
    CHECK_STATS(1u, 0u, 0u);
}

static int evaluations;

static int evaluate(void)
{
    return ++evaluations;
}

static void test_levels(void)
{
    capacity = 100u;
    now_us = 0u;
    /* Default level */
    PL_LOG_DEBUG("%d", evaluate());
    PL_CHECK_EQ(evaluations, 0);
    PL_LOG_INFO("%d", evaluate());
    PL_CHECK_EQ(evaluations, 1);
    CHECK_STATS(1u, 0u, 0u);

#undef PL_LOG_LEVEL
#define PL_LOG_LEVEL PL_LOG_LEVEL_DEBUG
    PL_LOG_DEBUG("%d", evaluate());
    check_line(last[1], "0.000000 D test: 2\n");
    CHECK_STATS(1u, 0u, 0u);

#undef PL_LOG_LEVEL
#define PL_LOG_LEVEL PL_LOG_LEVEL_ERROR
    PL_LOG_WARNING("%d", evaluate());
    PL_LOG_ERROR("%d", evaluate());
    PL_CHECK_EQ(evaluations, 3);
    CHECK_STATS(1u, 0u, 0u);

#undef PL_LOG_LEVEL
#define PL_LOG_LEVEL PL_LOG_LEVEL_NONE
    PL_LOG_ERROR("%d", evaluate());
    PL_CHECK_EQ(evaluations, 3);
    CHECK_STATS(0u, 0u, 0u);

#undef PL_LOG_LEVEL
#define PL_LOG_LEVEL PL_LOG_LEVEL_INFO
    /* One statement */
    if (evaluations == 0) {
        PL_LOG_ERROR("wrong branch");
    } else {
        PL_LOG_ERROR("right branch");
    }
    check_line(last[1], "0.000000 E test: right branch\n");
    CHECK_STATS(1u, 0u, 0u);
}

/* "0.000000 I test: " */
#define PREFIX_LEN 17u

static void test_size(void)
{
    char       text[PL_LOG_LINE_SIZE + 10];
    const char prefix[] = "0.000000 I test: ";

    capacity = 100u;
    now_us = 0u;
    for (size_t len = 0; len < sizeof text; ++len) {
        const size_t complete = PREFIX_LEN + len + 1u;

        for (size_t i = 0; i < len; ++i) {
            text[i] = (char)('a' + (int)(i % 26u));
        }
        text[len] = '\0';
        capacity = 1u;
        PL_LOG_INFO("%s", text);
        PL_CHECK_MEM_EQ(last[1], prefix, PREFIX_LEN);
        if (complete <= PL_LOG_LINE_SIZE) {
            PL_CHECK_EQ(last_len, complete);
            PL_CHECK_MEM_EQ(last[1] + PREFIX_LEN, text, len);
            CHECK_STATS(1u, 0u, 0u);
        } else {
            PL_CHECK_EQ(last_len, PL_LOG_LINE_SIZE);
            PL_CHECK_MEM_EQ(last[1] + PREFIX_LEN, text, PL_LOG_LINE_SIZE - PREFIX_LEN - 4u);
            PL_CHECK_MEM_EQ(last[1] + PL_LOG_LINE_SIZE - 4, "...\n", 4u);
            CHECK_STATS(1u, 0u, 1u);
        }
    }

    /* The module alone exceeds the line, and the message would exceed it again. */
    memset(text, 'm', sizeof text - 1u);
    text[sizeof text - 1u] = '\0';
    capacity = 1u;
    pl_log_write(PL_LOG_LEVEL_INFO, text, "%200d", 1);
    PL_CHECK_EQ(last_len, PL_LOG_LINE_SIZE);
    PL_CHECK_MEM_EQ(last[1], "0.000000 I mmm", 14u);
    PL_CHECK_MEM_EQ(last[1] + PL_LOG_LINE_SIZE - 5, "m...\n", 5u);
    CHECK_STATS(1u, 0u, 1u);
}

/* A character that the C library cannot convert, after a prefix of every length. Not on targets:
 * their C libraries may not support %ls. */
static void test_not_formatted(void)
{
#ifdef __unix__
    char module[PL_LOG_LINE_SIZE + 1];

    now_us = 0u;
    for (size_t len = 0; len < sizeof module; ++len) {
        /* "0.000000 I " and ": " */
        const size_t prefix = 11u + len + 2u;
        const size_t kept = prefix < PL_LOG_LINE_SIZE - 4u ? prefix : PL_LOG_LINE_SIZE - 4u;

        memset(module, 'm', len);
        module[len] = '\0';
        capacity = 1u;
        pl_log_write(PL_LOG_LEVEL_INFO, module, "%ls", L"\x00E9");
        PL_CHECK_EQ(last_len, kept + 4u);
        PL_CHECK_MEM_EQ(last[1], "0.000000 I ", 11u);
        PL_CHECK_MEM_EQ(last[1] + kept, "...\n", 4u);
        CHECK_STATS(1u, 0u, 1u);
    }
#endif
}

static void test_lost(void)
{
    now_us = 1000000u;
    calls = 0u;
    capacity = 1u;
    PL_LOG_INFO("0");
    PL_LOG_INFO("1");
    PL_LOG_INFO("2");
    PL_LOG_INFO("3");
    CHECK_STATS(1u, 3u, 0u);
    /* One call for each message, and one for each message about a loss */
    PL_CHECK_EQ(calls, 6u);

    /* Space for the message about the loss only: the next message is lost and reported later. */
    capacity = 1u;
    PL_LOG_INFO("4");
    check_line(last[1], "1.000000 W log: 3 lines lost\n");
    CHECK_STATS(1u, 1u, 0u);

    capacity = 3u;
    PL_LOG_INFO("5");
    check_line(last[0], "1.000000 W log: 1 lines lost\n");
    check_line(last[1], "1.000000 I test: 5\n");
    PL_LOG_INFO("6");
    check_line(last[0], "1.000000 I test: 5\n");
    check_line(last[1], "1.000000 I test: 6\n");
    PL_CHECK_EQ(capacity, 0u);
    CHECK_STATS(3u, 0u, 0u);

    /* A lost line that is too long is counted in both counters. */
    PL_LOG_INFO("%200d", 1);
    CHECK_STATS(0u, 1u, 1u);
    capacity = 2u;
    PL_LOG_INFO("7");
    check_line(last[0], "1.000000 W log: 1 lines lost\n");
    CHECK_STATS(2u, 0u, 0u);
}

int main(void)
{
    test_before_init();
    test_format();
    test_levels();
    test_size();
    test_not_formatted();
    test_lost();
    PL_CHECK_EQ(lock_depth, 0);
    return PL_CHECK_RESULT();
}
