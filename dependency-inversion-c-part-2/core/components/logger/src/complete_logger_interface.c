#include "logger_internal.h"

bool logger_log(logger_t *logger, const char *msg)
{
    return logger->ops->log(logger->context, msg);
}
