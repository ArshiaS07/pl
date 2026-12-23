/**
 * @file  pl_log.c
 * @brief Log messages of an application.
 */
#include "pl_log.h"

#include <assert.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define ELLIPSIS     "..."
#define ELLIPSIS_LEN (sizeof ELLIPSIS - 1u)

static_assert(PL_LOG_LINE_SIZE >= 64, "a message about lost lines must fit");

#define US_PER_S 1000000u

typedef struct {
    char   text[PL_LOG_LINE_SIZE];
    size_t len;
    bool   truncated;
} line_t;

static pl_log_config_t config;

/* Accessed with the lock held. */
static pl_log_stats_t stats;
static uint32_t       lost_reported; /* part of stats.lost that is contained in the log */

static uint32_t lock(void)
{
    return config.lock != NULL ? config.lock(config.ctx) : 0u;
}

static void unlock(uint32_t state)
{
    if (config.unlock != NULL) {
        config.unlock(config.ctx, state);
    }
}

static void append_args(line_t *line, const char *format, va_list args)
{
    /* The line feed replaces the terminating null character. */
    const size_t size = sizeof line->text - line->len;
    const int    n = vsnprintf(line->text + line->len, size, format, args);

    if (n < 0) {
        line->truncated = true;
    } else if ((size_t)n >= size) {
        line->len = sizeof line->text - 1u;
        line->truncated = true;
    } else {
        line->len += (size_t)n;
    }
}

#ifdef __GNUC__
__attribute__((format(printf, 2, 3)))
#endif
static void append(line_t *line, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    append_args(line, format, args);
    va_end(args);
}

static void begin(line_t *line, pl_log_level_t level, const char *module)
{
    line->len = 0u;
    line->truncated = false;
    if (config.time_us != NULL) {
        const uint64_t us = config.time_us(config.ctx);

        append(line, "%" PRIu32 ".%06" PRIu32 " ", (uint32_t)(us / US_PER_S),
               (uint32_t)(us % US_PER_S));
    }
    append(line, "%c %s: ", "-EWID"[level], module);
}

/* Passes the line to the output. */
static bool end(line_t *line)
{
    if (line->truncated) {
        /* The text may be shorter if it was not formatted. */
        if (line->len > sizeof line->text - 1u - ELLIPSIS_LEN) {
            line->len = sizeof line->text - 1u - ELLIPSIS_LEN;
        }
        memcpy(line->text + line->len, ELLIPSIS, ELLIPSIS_LEN);
        line->len += ELLIPSIS_LEN;
    }
    line->text[line->len] = '\n';
    ++line->len;
    return config.output != NULL && config.output(config.ctx, line->text, line->len);
}

/* Logs the number of lost lines that the log does not contain yet. */
static void report_lost(line_t *line)
{
    uint32_t state = lock();
    uint32_t lost = stats.lost - lost_reported;

    lost_reported = stats.lost;
    unlock(state);
    if (lost == 0u) {
        return;
    }
    begin(line, PL_LOG_LEVEL_WARNING, "log");
    append(line, "%" PRIu32 " lines lost", lost);
    state = lock();
    if (end(line)) {
        ++stats.lines;
    } else {
        lost_reported -= lost;
    }
    unlock(state);
}

void pl_log_init(const pl_log_config_t *c)
{
    assert(c != NULL);
    assert(c->output != NULL);
    assert((c->lock == NULL) == (c->unlock == NULL));
    config = *c;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): called by the macros only. */
void pl_log_write(pl_log_level_t level, const char *module, const char *format, ...)
{
    line_t   line;
    uint32_t state;
    va_list  args;

    assert(level >= PL_LOG_LEVEL_ERROR && level <= PL_LOG_LEVEL_DEBUG);
    assert(module != NULL);
    assert(format != NULL);

    report_lost(&line);
    begin(&line, level, module);
    va_start(args, format);
    append_args(&line, format, args);
    va_end(args);

    state = lock();
    if (line.truncated) {
        ++stats.truncated;
    }
    if (end(&line)) {
        ++stats.lines;
    } else {
        ++stats.lost;
    }
    unlock(state);
}

void pl_log_stats(pl_log_stats_t *s)
{
    assert(s != NULL);

    const uint32_t state = lock();

    *s = stats;
    unlock(state);
}
