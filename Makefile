# SIA build — GNU Make (mingw32-make / make)
# Standar default: C++14 (-std=c++1y) agar TDM-GCC 4.9.2 bisa dipakai.
# Compiler modern: make CXXSTD=c++17

CXX ?= g++
# GNU Make memiliki default CC=cc; pada Windows cc biasanya tidak tersedia.
CC  = gcc
CXXSTD ?= c++1y
CSTD   ?= c99

SQLITE_DIR := third_party/sqlite/sqlite-amalgamation-3550000
BUILD      := build
INCLUDES   := -Iinclude -I$(SQLITE_DIR) -Itests
CXXFLAGS   := -Wall -Wextra -Wpedantic -std=$(CXXSTD) $(INCLUDES) -MMD -MP
CFLAGS     := -std=$(CSTD) -D_WIN32_WINNT=0x0600 $(INCLUDES) -MMD -MP

# Dependency file dihasilkan bersama objek; -include tidak error saat belum ada.
-include $(wildcard $(BUILD)/*.d)

LIB_SRCS := \
	src/db/Database.cpp \
	src/db/Statement.cpp \
	src/db/Transaction.cpp \
	src/models/Grade.cpp \
	src/repository/StudentRepository.cpp \
	src/repository/CourseRepository.cpp \
	src/repository/GradeRepository.cpp \
	src/analytics/Analytics.cpp \
	src/util/InputValidator.cpp \
	src/service/AcademicService.cpp

LIB_OBJS  := $(addprefix $(BUILD)/,$(notdir $(LIB_SRCS:.cpp=.o)))
MAIN_OBJ  := $(BUILD)/main.o
SQLITE_OBJ := $(BUILD)/sqlite3.o
TEST_SRCS := tests/test_algorithms.cpp tests/test_analytics.cpp tests/test_db.cpp tests/test_cli_args.cpp
TEST_BINS := $(addprefix $(BUILD)/,$(notdir $(TEST_SRCS:.cpp=.exe)))

vpath %.cpp src/db src/models src/repository src/analytics src/util src/service src tests

.PHONY: all tests run-tests clean

all: $(BUILD)/sia.exe

tests: $(TEST_BINS)

run-tests: tests
	$(BUILD)/test_algorithms.exe
	$(BUILD)/test_analytics.exe
	$(BUILD)/test_db.exe
	$(BUILD)/test_cli_args.exe

$(BUILD):
	@powershell -NoProfile -Command "New-Item -ItemType Directory -Force -Path '$(BUILD)' | Out-Null"

$(BUILD)/%.o: %.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/sqlite3.o: $(SQLITE_DIR)/sqlite3.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/sia.exe: $(LIB_OBJS) $(MAIN_OBJ) $(SQLITE_OBJ)
	$(CXX) -std=$(CXXSTD) $^ -o $@

$(BUILD)/test_%.exe: $(BUILD)/test_%.o $(LIB_OBJS) $(SQLITE_OBJ)
	$(CXX) -std=$(CXXSTD) $^ -o $@

clean:
	@powershell -NoProfile -Command "if (Test-Path '$(BUILD)') { Remove-Item -Recurse -Force '$(BUILD)' }"
