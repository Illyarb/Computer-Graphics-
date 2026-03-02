CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++11

DEPS = bitmap_operations.h shapes.h model.h dicoor.h

OBJ = main.o bitmap_operations.o shapes.o model.o

all: main

main: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp $(DEPS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

main.o: main.cpp bitmap_operations.h shapes.h model.h
bitmap_operations.o: bitmap_operations.cpp bitmap_operations.h dicoor.h
shapes.o: shapes.cpp shapes.h bitmap_operations.h dicoor.h
model.o: model.cpp model.h dicoor.h

clean:
	rm -f *.o main
