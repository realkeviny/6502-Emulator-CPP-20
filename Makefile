CLANG_BUILD_DIR ?= build-clang
CLANG_PROFILE   ?= clang-cl
CMAKE_GEN       ?= Ninja Multi-Config

.PHONY: prepare dependency conan_d conan_r clean \
	prepare_clang conan_clang_d conan_clang_r conan_clang_all \
	cmake_clang build_clang_d build_clang_r clean_clang clean_all

# --- Original targets (MSVC / default) ---
prepare:
	cmake -E rm -rf build
	cmake -E make_directory build

clean:
	cmake -E rm -rf build

dependency:
	cd build && cmake .. --graphviz=graph.dot && dot -Tpng graph.dot -o graphimage.png

conan_d: prepare
	cd build && conan install .. -s build_type=Debug -s compiler.cppstd=23 --output-folder=. --build=missing

conan_r: prepare
	cd build && conan install .. -s build_type=Release -s compiler.cppstd=23 --output-folder=. --build=missing

# --- Clang (clang-cl) + Ninja Multi-Config ---
prepare_clang:
	cmake -E rm -rf $(CLANG_BUILD_DIR)
	cmake -E make_directory $(CLANG_BUILD_DIR)

clean_clang:
	cmake -E rm -rf $(CLANG_BUILD_DIR)

clean_all: clean clean_clang

conan_clang_d: prepare_clang
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Debug -s compiler.cppstd=23 --output-folder=. --build=missing

conan_clang_r: prepare_clang
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Release -s compiler.cppstd=23 --output-folder=. --build=missing

conan_clang_all: prepare_clang
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Debug -s compiler.cppstd=23 --output-folder=. --build=missing
	cd $(CLANG_BUILD_DIR) && conan install .. -pr=$(CLANG_PROFILE) -s build_type=Release -s compiler.cppstd=23 --output-folder=. --build=missing

cmake_clang:
	cd $(CLANG_BUILD_DIR) && cmake .. -G "$(CMAKE_GEN)" -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake

build_clang_d:
	cmake --build $(CLANG_BUILD_DIR) --config Debug

build_clang_r:
	cmake --build $(CLANG_BUILD_DIR) --config Release