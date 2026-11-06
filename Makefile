CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11
TARGET = ifj
SOURCES = main.c scanner.c parser.c str_manage.c expressions.c
TEST_TARGET = tests/test_parser_prolog
TEST_SOURCES = tests/test_parser_prolog.c tests/test_utils.c scanner.c parser.c str_manage.c  expressions.c

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SOURCES) scanner.h parser.h str_manage.h expressions.h
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SOURCES) scanner.h parser.h str_manage.h expressions.h
	$(CC) $(CFLAGS) $(TEST_SOURCES) -o $(TEST_TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET)
