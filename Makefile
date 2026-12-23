TARGET := mucc

CC := clang
OPT := -O2
CFLAGS := -std=c23 -Wall -Wextra -Wpedantic -Werror $(OPT)

SRCS := common.c lexer.c mucc.c unicode.c
OBJS := $(SRCS:.c=.o)
DEPS := $(OBJS:.o=.d)

TESTS := utf8

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

.PHONY: all fmt test clean

test_unicode: test_unicode.c
	$(CC) $(CFLAGS) -g $^ -o $@

test_lexer: test_lexer.c unicode.c
	$(CC) $(CFLAGS) -g $^ -o $@

test: test_unicode test_lexer
	./test_unicode
	./test_lexer

all: $(TARGET)

fmt:
	@clang-format -i $(SRCS)

clean:
	rm -rf $(OBJS) $(DEPS) $(TARGET)
