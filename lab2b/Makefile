CC = gcc
CFLAGS = -pthread -Wall -Wextra -g -O2 -std=gnu11 -o

default: build

build: SortedList.h SortedList.c lab2_list.c lab2_list.h
	$(CC) $(CFLAGS) lab2_list SortedList.c lab2_list.c

dist:  tests graphs 
	tar -czvf lab2b-105021006.tar.gz lab2_list.gp Makefile README SortedList.h SortedList.c lab2b_1.png \
		lab2b_2.png lab2b_3.png lab2b_4.png lab2b_5.png test.sh lab2_list.c lab2_list.h lab2b_list.csv

tests: build
	chmod +x test.sh;
	-rm lab2b_list.csv;
	-./test.sh >> lab2b_list.csv;

graphs: tests
	chmod +x lab2_list.gp;
	./lab2_list.gp;

clean:
	-rm lab2_list lab2b-105021006.tar.gz;
