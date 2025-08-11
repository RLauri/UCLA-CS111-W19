default: lab3b.py
	-rm -f lab3b # in case some other file called lab3b exists
	ln -s lab3b.py lab3b
	chmod +x lab3b

dist:
	tar -czvf lab3b-105021006.tar.gz lab3b.py README Makefile

clean:
	-rm -f lab3b lab3b-105021006.tar.gz
