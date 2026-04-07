CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2 -Iinclude -Isrc
AR_SRC   = src/registry.c src/decomposer.c src/matcher.c \
           src/ranker.c src/planner.c src/plugin_loader.c

all: libagent_router.a demo test_runner

libagent_router.a: $(AR_SRC)
	$(CC) $(CFLAGS) -c $(AR_SRC)
	ar rcs $@ *.o
	rm -f *.o

demo: example/main.c libagent_router.a
	$(CC) $(CFLAGS) -o $@ $< -L. -lagent_router

test_runner: test/test_router.c libagent_router.a
	$(CC) $(CFLAGS) -o $@ $< -L. -lagent_router

test: test_runner
	./test_runner

clean:
	rm -f *.o *.a demo test_runner

.PHONY: all test clean
