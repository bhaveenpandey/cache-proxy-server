CXX := g++
CXXFLAGS := -std=c++17 -Wall -O2 -pthread
SRC := src/main.cpp src/ProxyServer.cpp src/HttpUtils.cpp
TARGET := proxy_server

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

.PHONY: all clean
