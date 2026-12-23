/**
 * @file  test_pl_log_asserts.c
 * @brief The asserts of pl_log. The case named by argv[1] passes one invalid argument; the test
 *        passes when the assert fires (pl_add_assert_test).
 */
#include "pl_check.h"
#include "pl_log.h"

#include <stdio.h>
#include <string.h>

static bool output(void *ctx, const char *line, size_t len)
{
    (void)ctx;
    (void)line;
    (void)len;
    return true;
}

static uint32_t lock(void *ctx)
{
    (void)ctx;
    return 0u;
}

static void unlock(void *ctx, uint32_t state)
{
    (void)ctx;
    (void)state;
}

int main(int argc, char **argv)
{
    const char *name = argc > 1 ? argv[1] : "";

    pl_check_expect_assert();
    if (strcmp(name, "init_null") == 0) {
        pl_log_init(NULL);
    } else if (strcmp(name, "init_no_output") == 0) {
        pl_log_init(&(pl_log_config_t){.output = NULL});
    } else if (strcmp(name, "init_lock_only") == 0) {
        pl_log_init(&(pl_log_config_t){.output = output, .lock = lock});
    } else if (strcmp(name, "init_unlock_only") == 0) {
        pl_log_init(&(pl_log_config_t){.output = output, .unlock = unlock});
    } else if (strcmp(name, "write_level_none") == 0) {
        pl_log_write(PL_LOG_LEVEL_NONE, "m", "f");
    } else if (strcmp(name, "write_level_5") == 0) {
        /* NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): invalid on purpose. */
        pl_log_write((pl_log_level_t)5, "m", "f");
    } else if (strcmp(name, "write_null_module") == 0) {
        pl_log_write(PL_LOG_LEVEL_INFO, NULL, "f");
    } else if (strcmp(name, "write_null_format") == 0) {
        /* Through a variable: the compiler rejects a constant. */
        const char *volatile format = NULL;

        pl_log_write(PL_LOG_LEVEL_INFO, "m", format, 0);
    } else if (strcmp(name, "stats_null") == 0) {
        pl_log_stats(NULL);
    }
    (void)puts("no assertion fired");
    return 1;
}
