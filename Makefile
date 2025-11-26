CC = gcc
UNAME_S := $(shell uname -s)
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L
ifeq ($(UNAME_S),Linux)
    LDFLAGS = -lrt -lpthread
else
    LDFLAGS = -lpthread
endif

TARGETS = cook savage observer
SOURCES = cook.c savage.c observer.c shared.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean

all: $(TARGETS)

cook: cook.o shared.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

savage: savage.o shared.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

observer: observer.o shared.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c shared.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGETS) $(OBJECTS)
	rm -f /tmp/cannibals_fifo
	rm -f /dev/shm/cannibals_*

clean-all: clean
	-rm -f /dev/shm/cannibals_*
	-sem_unlink /cannibals_empty
	-sem_unlink /cannibals_full
	-sem_unlink /cannibals_mutex
	-sem_unlink /cannibals_obs_sem
	-shm_unlink /cannibals_pot
	-shm_unlink /cannibals_obs_shm

