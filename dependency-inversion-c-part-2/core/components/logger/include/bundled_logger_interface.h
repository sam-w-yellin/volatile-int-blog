#pragma once

#include "context_logger_interface.h"

typedef struct
{
    const context_logger_interface_t *ops;
    void *context;
} bundled_logger_t;

static inline bool bundled_logger_init(const bundled_logger_t *logger)
{
    return logger->ops->init(logger->context);
}

static inline bool bundled_logger_log(const bundled_logger_t *logger, const char *msg)
{
    return logger->ops->log(logger->context, msg);
}
