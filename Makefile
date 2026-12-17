CXX      := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Werror -O2 -g -Iinclude -pthread

SRC      := src/disk_manager.cpp
TEST_DAY1:= tests/test_disk_manager.cpp

all: test_day1

test_day1: $(SRC) $(TEST_DAY1)
	$(CXX) $(CXXFLAGS) $(SRC) $(TEST_DAY1) -o test_day1
	./test_day1

clean:
	rm -f test_day1 *.db