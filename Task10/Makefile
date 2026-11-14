all: Megiddo.o test.o
	g++ Megiddo.o test.o && rm *.o

Megiddo.o: Megiddo.cpp Megiddo.h
	g++ -c Megiddo.cpp

test.o: test.cpp Megiddo.h
	g++  -c test.cpp
