.PHONY: all server client clean

CXX := clang++
BUILD_DIR := build

CXXFLAGS := -std=c++23 -Wall -Wextra

ifeq ($(OS),Windows_NT)
	SERVER_TARGET := $(BUILD_DIR)/server.exe
	CLIENT_TARGET := $(BUILD_DIR)/client.exe
	LDLIBS := -lws2_32 -lwinmm
	MKDIR := mkdir "$(BUILD_DIR)" 2>nul || exit /b 0
	RMDIR := rmdir /s /q "$(BUILD_DIR)" 2>nul || exit /b 0
else
	SERVER_TARGET := $(BUILD_DIR)/server
	CLIENT_TARGET := $(BUILD_DIR)/client
	LDLIBS :=
	MKDIR := mkdir -p "$(BUILD_DIR)"
	RMDIR := rm -rf "$(BUILD_DIR)"
endif

all: server client

$(BUILD_DIR):
	$(MKDIR)

server: $(SERVER_TARGET)

$(SERVER_TARGET): Server/main.cpp enet_impl.cpp | $(BUILD_DIR)
	@echo "Compiling and assembling server"
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

client: $(CLIENT_TARGET)

$(CLIENT_TARGET): Client/main.cpp enet_impl.cpp | $(BUILD_DIR)
	@echo "Compiling and assembling client"
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

clean:
	$(RMDIR)
