CC = gcc
CFLAGS = -Wall -Wextra -g -std=c99 -o

all: lab0

lab0: lab0.c
	$(CC) $(CFLAGS) lab0 lab0.c

clean:
	rm lab0 lab0-105021006.tar.gz

dist: 
	tar -czvf lab0-105021006.tar.gz Makefile README lab0.c backtrace.png breakpoint.png

check: all badin badout segfault catch normalop

badin: # tests that the program exits with status 2 when the input option can't be opened
	rm -f testinput;
	./lab0 --input=testinput; test $$? -eq 2;

badout: # tests that the program exits with status 3 when the output option can't be written to/overwritten
	touch mockinput;
	touch badoutput;
	chmod 000 badoutput;
	./lab0 --input=mockinput --output=badoutput; test $$? -eq 3;
	rm -f mockinput;
	rm -f badoutput;

segfault: # tests that the program creates a segfault and exits with status code 139, and still does this when it had --catch enabled then disabled with --dump-core
	./lab0 --segfault; test $$? -eq 139;
	./lab0 --catch --dump-core --segfault; test $$? -eq 139;

catch: # tests that the program exits with status 4 when --catch is enabled and a segfault is triggered
	./lab0 --catch --segfault; test $$? -eq 4;

normalop: # tests that the program finishes successfully (exits with status 0) under basic input output option mixtures
	touch mockinput;
	touch mockoutput;
	./lab0 < mockinput > mockoutput; test $$? -eq 0;
	./lab0 --input=mockinput --output=mockoutput; test $$? -eq 0;
	./lab0 --input=mockinput > mockoutput; test $$? -eq 0;
	./lab0 --output=mockoutput < mockinput; test $$? -eq 0;
	rm -f mockinput;
	rm -f mockoutput;	
	
