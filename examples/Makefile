CC = gcc
LD = $(CC)
CFLAGS := -Wall -Werror -Wpedantic -MD -fPIC -g -ggdb $(CFLAGS)
LDFLAGS := -shared -fPIC $(LDFLAGS)

# root src dir for the ordinary files we want to test
SRC_DIR = ../src
OBJ_DIR = ../build
ABS_ROOT_DIR = $(realpath .)
DEFINES = -DEXECUTABLE="$(realpath ..)/electrotest"

# test specific settings
BUILD_DIR = build
BIN_DIR = test_bins
COMMON_SRCS = stdio_helpers.c # common files in this dir included in all tests
# test sources are scanned automatically, must match 'test_*.c'

# testrunner lib specific
TESTRUNNER_DIR = $(ABS_ROOT_DIR)/testrunner
TEST_LIB_DIR = $(TESTRUNNER_DIR)/lib/
TEST_LIB_SO = $(TEST_LIB_DIR)/libtestrunner.so
TEST_MAIN_OBJ = $(TESTRUNNER_DIR)/build/testmain.o
TEST_LIB = testrunner

# include header dirs
SRC_DIRS = $(sort $(dir $(wildcard $(SRC_DIR)/*/)))
SRC_INC_DIRS = -I$(SRC_DIR) $(patsubst %,-I%,$(SRC_DIRS))
INC_DIRS = $(SRC_INC_DIRS) -I$(TESTRUNNER_DIR)/src -I.

# boiler plate for makefile to work
COMMON_OBJS = $(patsubst %,$(BUILD_DIR)/%,$(COMMON_SRCS:.c=.o))
TEST_SRCS = $(wildcard test_*.c)
TEST_OBJS = $(patsubst %,$(BUILD_DIR)/%,$(TEST_SRCS:.c=.o))
TEST_BINS = $(patsubst %,$(BIN_DIR)/%,$(TEST_SRCS:.c= ))
TEST_ALL_OBJS := $(TEST_OBJS) $(TEST_MAIN_OBJ)
ifneq ($(COMMON_OBJS),)
COMMON_LIB_SO := $(BUILD_DIR)/libcommon.so
LINK_COMMON_LIB = -lcommon -L$(ABS_ROOT_DIR)/$(BUILD_DIR) \
				  -Wl,-rpath,$(ABS_ROOT_DIR)/$(BUILD_DIR)
endif

# lookup in parent src dir, make sure only included once
DEPEND_FILES_SUB_DIRS := $(patsubst test_%,$(SRC_DIR)/**/%,$(TEST_SRCS))
DEPEND_FILES := $(patsubst test_%,$(SRC_DIR)/%,$(TEST_SRCS))
DEPEND_SRCS  := $(sort $(wildcard $(DEPEND_FILES)) \
                      $(wildcard $(DEPEND_FILES_SUB_DIRS)))
DEPEND_OBJS = $(patsubst %,$(BUILD_DIR)/%,$(notdir $(DEPEND_SRCS:.c=.o)))
TEST_ALL_OBJS += $(DEPEND_OBJS)

# global rules
.PHONY: all
all: $(TEST_LIB_SO) test $(BIN_DIR)/testall

.PHONY: test
test: $(BUILD_DIR) $(BIN_DIR) $(COMMON_OBJS) $(TEST_BINS)

.PHONY: clean
clean:
	make clean -C $(TESTRUNNER_DIR)
	rm -rf $(BIN_DIR) $(BUILD_DIR)

# build rules from here on
$(BIN_DIR)/testall: $(TEST_ALL_OBJS) $(COMMON_LIB_SO)
	$(CC) -o $(BIN_DIR)/testall $(TEST_ALL_OBJS) -l$(TEST_LIB) \
	      -L$(TEST_LIB_DIR)  -Wl,-wrap,exit \
		  -Wl,-rpath,$(TEST_LIB_DIR) $(LINK_COMMON_LIB)

$(TEST_LIB_SO):
	make -C $(TESTRUNNER_DIR)

$(COMMON_LIB_SO): $(COMMON_OBJS) $(DEPEND_OBJS)
	$(CC) -o $@ $^ $(LDFLAGS) -lm

$(COMMON_OBJS): $(BUILD_DIR)/%.o : ./%.c
	$(CC) $(CFLAGS) $(INC_DIRS) $(DEFINES) -c -o $@ $<

$(TEST_BINS): $(BIN_DIR)/% : $(BUILD_DIR)/%.o $(DEPEND_OBJS) $(COMMON_LIB_SO)
	$(eval $@_DEPEND_O = $(patsubst test_%,%,$(notdir $<)))
	$(eval $@_DEPEND_OBJ = $(filter %$($@_DEPEND_O),$(DEPEND_OBJS)))
	$(CC) -o $@ $(TEST_MAIN_OBJ) $< $($@_DEPEND_OBJ) -l$(TEST_LIB) \
			-L$(TEST_LIB_DIR) -Wl,-wrap,exit -Wl,-rpath,$(TEST_LIB_DIR) \
			$(LINK_COMMON_LIB)

$(TEST_OBJS): $(BUILD_DIR)/%.o : %.c
	$(CC) $(CFLAGS) $(INC_DIRS) $(DEFINES) -c -o $@ $<

$(DEPEND_OBJS): $(DEPEND_SRCS)
	$(eval $@_DEPEND_CSRC = $(filter %$(notdir $(@:.o=.c)),$(DEPEND_SRCS)))
	$(CC) $(CFLAGS) $(SRC_INC_DIRS) $(DEFINES) -c -o $@ $($@_DEPEND_CSRC)

# create dirs
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR) $(LIB_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# header dependencies
-include $(OBJS:.o=.d)