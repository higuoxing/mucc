TARGET := mucc

CC := clang
OPT := -O2
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror $(OPT)

SRCS := mucc.c
OBJS := $(SRCS:.c=.o)
DEPS := $(OBJS:.o=.d)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

.PHONY: all fmt clean

all: $(TARGET)

fmt:
	@clang-format -i $(SRCS)

clean:
	rm -rf $(OBJS) $(DEPS) $(TARGET)
