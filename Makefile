CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11
TARGET = ifj
SOURCES = main.c scanner.c parser.c str_manage.c

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) scanner.h parser.h str_manage.h
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
