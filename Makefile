CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11
TARGET = ifj26
SOURCES = main.c scanner.c parser.c str_manage.c expressions.c errors.c ast.c semantics.c symtable.c scope.c codegen.c
HEADERS = scanner.h parser.h str_manage.h expressions.h errors.h ast.h semantics.h symtable.h scope.h types.h codegen.h

.PHONY: all run test test-semantics test-memory test-parser test-codegen-deep clean

# Accept both `make run file.scala` and `make run PROGRAM=file.scala`.
PROGRAM ?= $(word 2,$(MAKECMDGOALS))

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	@if [ -z "$(PROGRAM)" ]; then \
		printf 'Pouzitie: make run <program.scala>\n' >&2; \
		exit 64; \
	fi
	./run_program.sh "$(PROGRAM)"

# Make treats the source path after `run` as another goal; declare it as a
# no-op target because the actual work is done by the `run` recipe above.
ifneq ($(filter run,$(MAKECMDGOALS)),)
RUN_ARG := $(word 2,$(MAKECMDGOALS))
ifneq ($(strip $(RUN_ARG)),)
.PHONY: $(RUN_ARG)
$(RUN_ARG):
	@:
endif
endif

test:
	bash ./test_parser.sh
	bash ./test_semantics.sh

test-semantics:
	bash ./test_semantics.sh

test-memory:
	bash ./test_valgrind.sh

test-parser:
	bash ./test_parser.sh

test-codegen-deep:
	python3 tests/codegen_deep/run.py

clean:
	rm -f $(TARGET)
