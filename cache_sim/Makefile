CC = g++
CFLAGS = -g -O0 -std=c++17

# Source files
SRC = cache_sim.cpp vway/vway_cache.cpp set_associative/set_associative_cache.cpp
# Header files
HEADERS = base/base_cache.h vway/vway_cache.h set_associative/set_associative_cache.h

# Output binary
TARGET = cache_sim

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)
