.PHONY: all server client clean

CXX := clang++
BUILD_DIR := build

CXXFLAGS := -std=c++23 -Wall -Wextra

ifeq ($(OS),Windows_NT)
	SERVER_TARGET := $(BUILD_DIR)/server.exe
	CLIENT_TARGET := $(BUILD_DIR)/client.exe
	LDLIBS := -lws2_32 -lwinmm
	ifeq ($(filter %msys %cygwin,$(MAKE_HOST)),)
		SHELL := cmd.exe
		.SHELLFLAGS := /D /C
		WIN_BUILD_DIR := $(subst /,\,$(BUILD_DIR))
		MKDIR := if not exist "$(WIN_BUILD_DIR)\." mkdir "$(WIN_BUILD_DIR)"
		RMDIR := if exist "$(WIN_BUILD_DIR)\." rmdir /S /Q "$(WIN_BUILD_DIR)"
	endif
else
	SERVER_TARGET := $(BUILD_DIR)/server
	CLIENT_TARGET := $(BUILD_DIR)/client
	SERVER_THREAD_FLAGS := -pthread
	LDLIBS :=
endif

MKDIR ?= mkdir -p "$(BUILD_DIR)"
RMDIR ?= rm -rf "$(BUILD_DIR)"

all: server client

$(BUILD_DIR):
	$(MKDIR)

server: $(SERVER_TARGET)

$(SERVER_TARGET): Server/main.cpp enet_impl.cpp | $(BUILD_DIR)
	@echo "Compiling and assembling server"
	$(CXX) $(CXXFLAGS) $(SERVER_THREAD_FLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

client: $(CLIENT_TARGET)

$(CLIENT_TARGET): Client/main.cpp enet_impl.cpp | $(BUILD_DIR)
	@echo "Compiling and assembling client"
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

clean:
	$(RMDIR)
