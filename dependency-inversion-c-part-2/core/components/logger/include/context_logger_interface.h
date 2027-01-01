#pragma once

#include <stdbool.h>

typedef struct
{
    bool (*init)(void *context);
    bool (*log)(void *context, const char *msg);
} context_logger_interface_t;
