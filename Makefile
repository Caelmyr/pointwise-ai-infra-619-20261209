CC ?= cc
CFLAGS ?= -std=c11 -O3 -Wall -Wextra -Werror -pedantic
SOURCES = main.c input.c arena.c lease.c route.c

scratch-plan: $(SOURCES) plan.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)

test: scratch-plan
	sh tests/smoke.sh

clean:
	$(RM) scratch-plan

.PHONY: clean test
