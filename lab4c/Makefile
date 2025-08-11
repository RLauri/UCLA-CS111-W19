CC = gcc
FLAGS = -lm -lmraa -D_POSIX_C_SOURCE=201112L -Wall -Wextra -std=gnu11 -o
SSLFLAGS = -lssl -lcrypto

all: build

build: lab4c_tcp.c lab4c.h lab4c_tls.c
        $(CC) $(CFLAGS) lab4c_tcp lab4c_tcp.c
		$(CC) $(SSLFLAGS) $(CFLAGS) lab4c_tls lab4c_tls.c

dist: 
        tar -czvf lab4b-105021006.tar.gz lab4c.c lab4c.h README Makefile

clean:
        -rm -f lab4c-105021006.tar.gz lab4b
