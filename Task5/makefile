all: FileSystem.o test.o
	g++ FileSystem.o test.o && rm *.o

StringContainer.o: FileSystem.cpp FileSystem.h
	g++ -c FileSystem.cpp

test.o: test.cpp FileSystem.h
	g++ -c test.cpp
