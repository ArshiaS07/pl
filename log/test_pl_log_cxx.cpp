/**
 * @file  test_pl_log_cxx.cpp
 * @brief pl_log from C++: configuration and macros.
 */
#define PL_LOG_MODULE "cxx"
#include "pl_log.h"

#include "pl_check.h"

#include <cstring>
#include <string>

static bool output(void *ctx, const char *line, std::size_t len)
{
    static_cast<std::string *>(ctx)->append(line, len);
    return true;
}

int main()
{
    std::string           text;
    const pl_log_config_t config = {
        .output = output, .time_us = nullptr, .lock = nullptr, .unlock = nullptr, .ctx = &text};
    pl_log_stats_t stats;

    pl_log_init(&config);
    PL_LOG_ERROR("value %d", 5);
    PL_LOG_DEBUG("value %d", 6);
    PL_LOG_INFO("end");
    PL_CHECK(text == "E cxx: value 5\nI cxx: end\n");
    pl_log_stats(&stats);
    PL_CHECK_EQ(stats.lines, 2u);
    return PL_CHECK_RESULT();
}
