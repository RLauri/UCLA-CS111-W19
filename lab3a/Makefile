CC = g32
CFLAGS = -Wall -Wextra -O2 -std=c++14 -o

default: build

build: parser.cpp parser.h ext2_fs.h
	$(CC) $(CFLAGS) lab3a parser.cpp

dist:   
	tar -czvf lab3a-105021006.tar.gz Makefile parser.cpp parser.h ext2_fs.h README 

clean:
	-rm lab3a lab3a-105021006.tar.gz;
