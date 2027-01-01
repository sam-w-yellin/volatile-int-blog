#pragma once

#include "complete_logger_interface.h"
#include "context_logger_interface.h"

struct logger
{
    const context_logger_interface_t *ops;
    void *context;
};
