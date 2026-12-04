CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -std=c11 -Iinclude
TARGET  = ocsh
SRCS    = src/main.c src/builtins.c src/aliases.c src/executor.c src/vars.c src/script.c
OBJS    = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

src/%.o: src/%.c include/ocsh.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

re: clean all

.PHONY: all clean re