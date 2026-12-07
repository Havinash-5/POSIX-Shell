# Compiler and flags
CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
DEPFLAGS = -MMD -MP

# Keep source files, headers, and generated build files separate.
SRC_DIR = src
INCLUDE_DIR = include
BUILD_DIR = build

SRC = $(wildcard $(SRC_DIR)/*.cpp)
OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRC))
DEP = $(OBJ:.o=.d)
TARGET = myshell

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) -I$(INCLUDE_DIR) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

-include $(DEP)

clean:
	rm -f $(OBJ) $(DEP) $(TARGET)
	@if [ -d $(BUILD_DIR) ]; then rmdir $(BUILD_DIR); fi

run: all
	./$(TARGET)
