.PHONY: all test clean rebuild

all:
	cmake -B build -S .
	cmake --build build

test: all
	cmake --build build --target test

clean:
	rm -rf build

rebuild: clean all

