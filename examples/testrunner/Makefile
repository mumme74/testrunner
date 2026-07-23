CC = gcc
LD = $(CC)
CFLAGS := -Wall -Werror -Wpedantic -MD -fPIC -g -ggdb $(CFLAGS)
LDFLAGS := -shared -fPIC $(LDFLAGS) -Wl,-wrap,exit

LIBS = -lm
LIBNAME = testrunner
BUILD_DIR = build
TEST_DIR = test_bins
LIB_DIR = lib
SRC_DIR = src
ABS_ROOT_DIR = $(realpath .)

TARGET_SO = $(LIB_DIR)/lib$(LIBNAME).so
SRCS = testrunner.c executable_io.c
OBJS = $(patsubst %,$(BUILD_DIR)/%,$(SRCS:.c=.o))

TEST_MAIN_SRC = testmain.c
TEST_MAIN_OBJ = $(patsubst %,$(BUILD_DIR)/%,$(TEST_MAIN_SRC:.c=.o))

INTERNAL_TEST_SRCS = internaltests.c
INTERNAL_TEST_OBJS = $(patsubst %,$(BUILD_DIR)/%,$(INTERNAL_TEST_SRCS:.c=.o))
INTERNAL_TEST_TARGET = $(TEST_DIR)/$(INTERNAL_TEST_SRCS:.c= )

.PHONY: all
all: lib main test

.PHONY: lib
lib: $(BUILD_DIR) $(TARGET_SO)

.PHONY: test
test: $(TEST_DIR) $(INTERNAL_TEST_TARGET)

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR) $(LIB_DIR) $(TARGET_SO) $(TEST_DIR)

.PHONY: main
main: $(BUILD_DIR) $(TEST_MAIN_OBJ)

$(TARGET_SO): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS) $(LIBS)

$(TEST_MAIN_OBJ) \
$(OBJS): $(BUILD_DIR)/%.o : $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(INTERNAL_TEST_TARGET): $(INTERNAL_TEST_OBJS)
	$(CC) -o $@ $^ $(TEST_MAIN_OBJ) -l$(LIBNAME) -L$(LIB_DIR) \
	      -Wl,-rpath,$(ABS_ROOT_DIR)/$(LIB_DIR) -Wl,-wrap,exit

$(INTERNAL_TEST_OBJS): $(BUILD_DIR)/%.o : $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<


$(BUILD_DIR):
	mkdir -p $(BUILD_DIR) $(LIB_DIR)

$(TEST_DIR):
	mkdir -p $(TEST_DIR)

# header dependencies
-include $(OBJS:.o=.d)
-include $(INTERNAL_TEST_OBJS:.o=.d)