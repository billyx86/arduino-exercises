CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O1 -Wall -Wextra -Wpedantic
TARGET   := test_serial_read
SRC      := test_serial_read.cpp
DEPS     := shim.hpp ../../stringRead/stringRead.ino ../../serialMonitorInput/serialMonitorInput.ino

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SRC) $(DEPS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) test
