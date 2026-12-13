CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Ibackend/include
SRCS = backend/src/main.cpp \
       backend/src/RackLinkedList.cpp \
       backend/src/BookBST.cpp \
       backend/src/IssueQueue.cpp \
       backend/src/OperationStack.cpp \
       backend/src/LibrarySorter.cpp \
       backend/src/LibraryManager.cpp \
       backend/src/HttpServer.cpp

ifeq ($(OS),Windows_NT)
	TARGET = library_server.exe
	LDFLAGS = -static -lws2_32
else
	TARGET = library_server
	LDFLAGS = -pthread
endif

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET) 8080 data frontend

clean:
	rm -f library_server library_server.exe
