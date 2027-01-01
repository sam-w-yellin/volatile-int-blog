#pragma once

#include <stdbool.h>

typedef struct logger logger_t;

bool logger_log(logger_t *logger, const char *msg);
