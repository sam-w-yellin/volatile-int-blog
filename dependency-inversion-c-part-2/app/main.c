#include "file_logger_factory.h"
#include "worker.h"
#include <stdlib.h>

int main(void)
{
    logger_t *a = file_logger_create("a.log");
    logger_t *b = file_logger_create("b.log");

    bool ok = a && b &&
              worker_do_work(a, "A started") &&
              worker_do_work(b, "B started") &&
              worker_do_work(a, "A finished");

    file_logger_destroy(b);
    file_logger_destroy(a);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
