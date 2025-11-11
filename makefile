# Compiler
CXX = g++

# Compiler flags
CXXFLAGS = -w # Suppress all warnings

# Libraries
LIBS = -lssl -lcrypto -lz

# Source files
SRC = myvcs.cpp utils.cpp

# Output executable
TARGET = mgit

# Default target
all: $(TARGET)

# Build the target
$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LIBS)

# Clean up build artifacts
clean:
	rm -f $(TARGET)

# Phony targets
.PHONY: all clean
