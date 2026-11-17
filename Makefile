CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11
TARGET = ifj
SOURCES = main.c scanner.c parser.c str_manage.c expressions.c errors.c ast.c

.PHONY: all run test test-semantics clean

all: $(TARGET)

$(TARGET): $(SOURCES) scanner.h parser.h str_manage.h expressions.h errors.h ast.h
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test:
	bash ./test_parser.sh
	bash ./test_semantics.sh

test-semantics:
	bash ./test_semantics.sh

clean:
	rm -f $(TARGET)
