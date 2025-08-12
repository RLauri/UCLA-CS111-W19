C = gcc
CFLAGS = -Wall -Wextra -g -std=c11 -o

all: lab1

lab1: lab1.c
	$(CC) $(CFLAGS) simpsh lab1.c

clean: 
	rm simpsh lab1-105021006.tar.gz

dist: 
	tar -czvf lab1-105021006.tar.gz Makefile README lab1.c lab1C_105021006.pdf

check: lab1
	touch badinput;
	touch badoutput;
	touch goodinput;
	touch goodoutput;
	chmod -r badinput;
	chmod -w badoutput;
	./simpsh --rdonly badinput --wronly goodoutput; test $$? -eq 1;
	./simpsh --rdonly goodinput --wronly badoutput; test $$? -eq 1;
	./simpsh --rdonly goodinput --wronly goodoutput --command 0 1 2 ls -a; test $$? -eq 1;
	./simpsh --catch 11 --abort; test $$? -eq 11;
	./simpsh --rdonly goodinput --wronly goodoutput --command 0 1 1 bash -c "exit 42"; test $$? -eq 0;
	./simpsh --rdonly goodinput --wronly goodoutput --command 0 1 1 bash -c "exit 42" --wait; test $$? -eq 42;
	touch goodoutput2;
	./simpsh --rdonly goodinput --wronly goodoutput --wronly goodoutput2 --command 0 1 2 ls -a; test $$? -eq 0;
	./simpsh --pipe --rdonly goodinput --append --wronly goodoutput --command 2 1 3 cat --command sort 0 3 3 sort --wait; test $$? -eq 0;
	rm -f badinput;	
	rm -f badoutput;
	rm -f goodinput;
	rm -f goodoutput;
	rm -f goodoutput2;
