CC=gcc
CFLAGS=-O2 -std=c99 -Wall -Wextra
LDFLAGS=-lm

OBJS_COMMON=ecg_io.o filters.o pt_detect.o

all: preprocess_pt detect_pt

preprocess_pt: preprocess_pt.o $(OBJS_COMMON)
	$(CC) -o $@ $^ $(LDFLAGS)

detect_pt: detect_pt.o $(OBJS_COMMON)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o preprocess_pt detect_pt
