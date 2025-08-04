CXX = g++
CXXFLAGS = -std=c++17 -Wall -pthread

all: main

main: main.cpp Logger.cpp
	$(CXX) $(CXXFLAGS) -o main main.cpp Logger.cpp

clean:
	rm -f main *.o ProgramLogInfo.log
