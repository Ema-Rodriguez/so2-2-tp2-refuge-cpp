#!/bin/bash

set -e  # Exit immediately on error

# Get the project root directory (adapt if needed)
project_root="$( cd "$( dirname "${BASH_SOURCE[0]}" )/../" >/dev/null 2>&1 && pwd )"


function build_dir()
{
	# Create build directory
	build_dir="${project_root}/build"
	if [ -d "$build_dir" ]; then
	  echo -e "\n[INFO] Detected existing build directory. Removing it...\n"
	  rm -rf "$build_dir"
	fi

	mkdir "$build_dir"

	cd "$build_dir"
}


# Build configuration based on arguments
if [ "$1" == "test" ]; then
  	build_dir
	echo -e "\n[INFO] Building project with Ninja and tests...\n"
	cmake -GNinja -DTESTS=1 -DCOVERAGE=1 .. && ninja

elif [ "$1" == "cmake" ]; then
	build_dir
	echo -e "\n[INFO] Building project with cmake and tests in DEBUG mode...\n"
	cmake -DCMAKE_BUILD_TYPE=Debug -DCOVERAGE=1 .. && make -j2

elif [ "$1" == "cmake-ndbg" ]; then
	build_dir
	echo -e "\n[INFO] Building project with cmake and tests...\n"
	cmake -DCOVERAGE=1 .. && make -j2

elif [ "$1" == "" ]; then
	build_dir
	echo -e "\n[INFO] Building project with Ninja and no tests...\n"
  	cmake -GNinja .. && ninja

else
  	echo -e "\n[ERROR] Wrong option:"
  	echo "[INFO] add 'test' for ninja + tests."
	echo "[INFO] add 'cmake' for cmake + tests in DEBUG mode."
	echo "[INFO] add 'cmake-ndbg' for cmake + tests."
	echo "[INFO] add no options for ninja building without testing."
	exit 1
fi

if [ $? -ne 0 ]; then
	echo -e "\n[ERROR] During building process. Exiting..."
	exit 1
fi

echo -e "\n[INFO] Build completed."
