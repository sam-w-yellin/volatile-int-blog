#include "bundled_logger_interface.h"
#include "file_logger.h"
#include <stdlib.h>

static bool worker_do_work(const bundled_logger_t *logger, const char *msg)
{
    return bundled_logger_log(logger, msg);
}

int main(void)
{
    file_logger_context_t ctx_a = { .filename = "a.log" };
    file_logger_context_t ctx_b = { .filename = "b.log" };
    const bundled_logger_t a = { .ops = &file_logger, .context = &ctx_a };
    const bundled_logger_t b = { .ops = &file_logger, .context = &ctx_b };

    if (!bundled_logger_init(&a) || !bundled_logger_init(&b) ||
        !worker_do_work(&a, "A started") ||
        !worker_do_work(&b, "B started") ||
        !worker_do_work(&a, "A finished")) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
