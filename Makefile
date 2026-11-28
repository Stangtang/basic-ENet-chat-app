CXX := clang++

BUILD_DIR := build

ifeq ($(OS),Windows_NT)
	SERVER_TARGET := $(BUILD_DIR)/server.exe
	CLIENT_TARGET := $(BUILD_DIR)/client.exe
	CXXFLAGS := -std=c++23 -lws2_32 -lwinmm
else
	SERVER_TARGET := $(BUILD_DIR)/server
	CLIENT_TARGET := $(BUILD_DIR)/client
	CXXFLAGS := -std=c++23
endif

all:
	server client

server:
	@echo "Compiling and assembling server"
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) Server/main.cpp enet_impl.cpp -o $(SERVER_TARGET)

client:
	@echo "Compiling and assembling client"
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) Client/main.cpp enet_impl.cpp -o $(CLIENT_TARGET)

clean:
	rm -r $(BUILD_DIR)
