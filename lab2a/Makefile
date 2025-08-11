CC = gcc
CFLAGS = -pthread -Wall -Wextra -g -std=gnu11 -o

all: build

build: lab2_add.c lab2_add.h SortedList.h SortedList.c lab2_list.c lab2_list.h
	$(CC) $(CFLAGS) lab2_add lab2_add.c
	$(CC) $(CFLAGS) lab2_list SortedList.c lab2_list.c

dist: 
	tar -czvf lab2a-105021006.tar.gz *.gp Makefile README lab2_add.c lab2_add.h SortedList.h SortedList.c lab2_add.csv *.png testScript.sh lab2_list.c lab2_list.h testScript2.sh lab2_list.csv

tests: build
	chmod +x testScript.sh;
	chmod +x testScript2.sh;
	-rm lab2_add.csv;
	-rm lab2_list.csv;
	./testScript.sh >> lab2_add.csv;
	./testScript2.sh >> lab2_list.csv;

graphs: tests
	chmod +x lab2_add.gp;
	chmod +x lab2_list.gp;
	-./lab2_list.gp;
	./lab2_add.gp;

clean:
	rm *.png lab2_add lab2_list lab2a-105021006.tar.gz *.csv;
