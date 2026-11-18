CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11
TARGET = ifj26
SOURCES = main.c scanner.c parser.c str_manage.c expressions.c errors.c ast.c semantics.c symtable.c scope.c codegen.c
HEADERS = scanner.h parser.h str_manage.h expressions.h errors.h ast.h semantics.h symtable.h scope.h types.h codegen.h

.PHONY: all run test test-semantics test-memory clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test:
	bash ./test_parser.sh
	bash ./test_semantics.sh

test-semantics:
	bash ./test_semantics.sh

test-memory:
	bash ./test_valgrind.sh

test-parser:
	bash ./test_parser.sh

clean:
	rm -f $(TARGET)
