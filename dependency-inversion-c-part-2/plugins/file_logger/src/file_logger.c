#include "file_logger.h"
#include <stdio.h>

static bool file_logger_init(void *context)
{
    file_logger_context_t *ctx = context;
    FILE *f = fopen(ctx->filename, "w");
    return f != NULL && fclose(f) == 0;
}

static bool file_logger_log(void *context, const char *msg)
{
    file_logger_context_t *ctx = context;
    FILE *f = fopen(ctx->filename, "a");
    if (f == NULL) {
        return false;
    }

    bool written = fprintf(f, "%s\n", msg) >= 0;
    return fclose(f) == 0 && written;
}

const context_logger_interface_t file_logger = {
    .init = file_logger_init,
    .log = file_logger_log,
};
