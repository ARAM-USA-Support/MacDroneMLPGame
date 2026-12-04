CXX       := clang++
TARGET    := a.out
BUILD_DIR := build

CXXFLAGS  := -arch x86_64 -MMD -MP
LDFLAGS   := -arch x86_64 -O3
LIBS      := -framework Cocoa -framework Metal -framework QuartzCore

SRCS := \
	main2.mm \
	object3D.cpp \
	screen3D.cpp \
	simplifiedSurfaceSort.cpp \
	game.cpp \
	environment.c \
	trackSymbolic.c\
	trackSymbolic_DifferentiableFunctions.c \
	trackSymbolic_Node.c \
	trackSymbolic_functions.c \
	trackSymbolic_runner.c \
	trackSymbolic_symbolicNodeVector.c \
	trackSymbolic_doubleVector.c\
	trackSymbolic_ledger.c

OBJS := $(SRCS:%=$(BUILD_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LIBS)

$(BUILD_DIR)/%.mm.o: %.mm
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/%.cpp.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(DEPS)