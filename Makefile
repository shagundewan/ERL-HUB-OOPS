CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -pedantic -Iinclude
SRC = $(wildcard src/*.cpp)

erlhub: $(SRC) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o erlhub

demo: erlhub
	./erlhub --demo

clean:
	rm -f erlhub erlhub.exe *.dat *.tmp *.bak
