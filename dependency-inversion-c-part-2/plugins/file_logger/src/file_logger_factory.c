#include "file_logger_factory.h"
#include "file_logger.h"
#include "logger_internal.h"
#include <stdlib.h>

typedef struct
{
    logger_t base;
    file_logger_context_t context;
} file_logger_t;

logger_t *file_logger_create(const char *filename)
{
    file_logger_t *instance = malloc(sizeof *instance);
    if (instance == NULL) {
        return NULL;
    }

    instance->context.filename = filename;
    instance->base.ops = &file_logger;
    instance->base.context = &instance->context;
    if (!file_logger.init(&instance->context)) {
        free(instance);
        return NULL;
    }
    return &instance->base;
}

void file_logger_destroy(logger_t *logger)
{
    // base is the first member of file_logger_t.
    free((file_logger_t *)logger);
}
