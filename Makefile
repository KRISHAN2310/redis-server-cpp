CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -pthread -O2
SRC_DIR := src
OBJ_DIR := obj
SRCS := $(wildcard $(SRC_DIR)/*.cpp)
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))
TARGET := my_redis_server

.PHONY: all clean rebuild run
all: $(TARGET)
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -Iinclude -Isrc -c $< -o $@
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@
clean:
	rm -rf $(OBJ_DIR) $(TARGET)
rebuild: clean all
run: all
	./$(TARGET)
