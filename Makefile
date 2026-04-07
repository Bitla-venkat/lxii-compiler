CC = gcc
CFLAGS = -Wall -Wextra -g

SRCS = main.c lexer.c parser.c codegen.c
OBJS = $(SRCS:.c=.o)
EXEC = lxii

all: $(EXEC)

$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(EXEC) tests/*.s tests/*.o tests/out_*

.PHONY: all clean
