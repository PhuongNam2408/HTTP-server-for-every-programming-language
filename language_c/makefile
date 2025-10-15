CC := gcc
FLAGS := -Wall -Werror -g
INCLUDE_PATHS := -Iinc
EXE := build/bin/http_server
SRCS := \
src/core/main.c \
src/net/connection.c \
src/net/listener.c \
src/util/log.c
OBJS = $(patsubst src/%.c, build/obj/%.o, ${SRCS})

all: ${EXE}

# Build all source files (.c) to object files (.o)
${OBJS}: ${SRCS}
	$(CC) $(FLAGS) $(INCLUDE_PATHS) -c $< -o $@

# Link all object files into the execute file
${EXE}: ${OBJS}
	$(CC) $^ $(LDFLAGS) -o $@

clean:
	rm -f *.o main