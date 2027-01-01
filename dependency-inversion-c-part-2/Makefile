CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -Werror
LOGGER = core/components/logger
WORKER = core/components/worker
FILE_LOGGER = plugins/file_logger
CPPFLAGS = -I$(LOGGER)/include -I$(WORKER)/include
HEADERS = $(wildcard $(LOGGER)/include/*.h $(FILE_LOGGER)/include/*.h)

DEMOS = context_demo bundled_demo demo

all: $(DEMOS)

context_demo bundled_demo: %_demo: app/%.c $(FILE_LOGGER)/src/file_logger.c $(HEADERS)
	$(CC) $(CPPFLAGS) -I$(FILE_LOGGER)/include $(CFLAGS) $(filter %.c,$^) -o $@

worker.o: $(WORKER)/src/worker.c $(WORKER)/include/worker.h $(LOGGER)/include/complete_logger_interface.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

demo: app/main.c worker.o $(LOGGER)/src/complete_logger_interface.c \
      $(FILE_LOGGER)/src/file_logger.c $(FILE_LOGGER)/src/file_logger_factory.c \
      $(HEADERS) $(LOGGER)/private/logger_internal.h
	$(CC) $(CPPFLAGS) -I$(FILE_LOGGER)/include -I$(LOGGER)/private $(CFLAGS) $(filter %.c %.o,$^) -o $@

test: all
	@set -eu; root=$$(pwd); tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	for program in $(DEMOS); do \
	    mkdir "$$tmp/$$program"; cd "$$tmp/$$program"; \
	    "$$root/$$program"; "$$root/$$program"; \
	    printf 'A started\nA finished\n' | diff - a.log; \
	    printf 'B started\n' | diff - b.log; \
	    mkdir failure; cd failure; mkdir b.log; \
	    if "$$root/$$program"; then exit 1; fi; \
	    echo "$$program passed"; \
	done

clean:
	rm -f $(DEMOS) worker.o

.PHONY: all clean test
