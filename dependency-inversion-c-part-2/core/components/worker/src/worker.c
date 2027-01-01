#include "worker.h"

bool worker_do_work(logger_t *logger, const char *msg)
{
    return logger_log(logger, msg);
}
