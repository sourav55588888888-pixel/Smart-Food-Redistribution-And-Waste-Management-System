.PHONY: all run test demo clean
all:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build --parallel 2
run: all
	./build/foodbridge
test: all
	ctest --test-dir build --output-on-failure
demo: all
	./build/foodbridge --demo
clean:
	cmake --build build --target clean
