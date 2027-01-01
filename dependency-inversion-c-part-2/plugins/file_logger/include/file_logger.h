#pragma once

#include "context_logger_interface.h"

typedef struct
{
    const char *filename;
} file_logger_context_t;

extern const context_logger_interface_t file_logger;
