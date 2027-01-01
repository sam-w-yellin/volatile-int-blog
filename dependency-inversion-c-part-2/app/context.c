#include "file_logger.h"
#include <stdlib.h>

static bool worker_do_work(const context_logger_interface_t *logger,
                           void *context, const char *msg)
{
    return logger->log(context, msg);
}

int main(void)
{
    file_logger_context_t a = { .filename = "a.log" };
    file_logger_context_t b = { .filename = "b.log" };

    if (!file_logger.init(&a) || !file_logger.init(&b) ||
        !worker_do_work(&file_logger, &a, "A started") ||
        !worker_do_work(&file_logger, &b, "B started") ||
        !worker_do_work(&file_logger, &a, "A finished")) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
