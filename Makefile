all: parent child

parent: process_parent.cpp
	g++ -std=c++17 -O2 -o process_parent process_parent.cpp

child: process_child.cpp
	g++ -std=c++17 -O2 -o process_child process_child.cpp

clean:
	rm -f process_parent process_child
