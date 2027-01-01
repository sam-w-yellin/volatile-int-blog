#pragma once

#include "complete_logger_interface.h"

// The filename must remain valid until file_logger_destroy().
logger_t *file_logger_create(const char *filename);
void file_logger_destroy(logger_t *logger);
