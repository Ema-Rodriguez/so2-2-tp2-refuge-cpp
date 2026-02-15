#!/bin/bash

initial_dir = "${PWD}"

# Run tests
echo -e "\n[INFO] Running tests...\n"
cd "${PWD}"/build
ctest --output-on-failure

# Run valgrind
echo -e "\n[INFO] Running Valgrind...\n"

valgrind --leak-check=full ctest --output-on-failure

cd ..

# Run lcov
echo -e "\n[INFO] Checking code coverage...\n"
# Set arguments
arguments="--capture "

# Set working directory
if [[ -d "build/tests/unit" ]]; then
    arguments+="--directory build/tests/unit "
fi

if [[ -d "build/tests/component" ]]; then
    arguments+="--directory build/tests/component "
fi

if [[ -d "build/tests" ]]; then
    arguments+="--directory build/tests "
fi

# Set output file
arguments+="--output-file build/coverage.info "

# Disable branch coverage with updated option
arguments+="--rc branch_coverage=0 "

# Include test files
include_files=""
for file in $(find src/ include/ lib/critical lib/emergency -type f -regextype posix-extended -regex ".*\.(hpp|cpp|h|c)"); do
    echo -e "\nIncluding file: $file for coverage"
    include_files+="--include $(pwd)/$file "
done

arguments+="$include_files"

# Execute lcov with the constructed arguments
echo -e "\nExecuting: lcov $arguments\n"
lcov $arguments

# Validate coverage
echo -e "\n[INFO] Validating coverage...\n"

# Obtain the coverage data
coverageData=($(lcov --list build/coverage.info | tail -n1 | grep -oE '[0-9.]+%'))

# Check if lines the coverage is greater than 20%
linesCoverage=$(echo "${coverageData[0]}" | sed 's/%//')
echo -e "\nLines coverage is: $linesCoverage %"
if ! (( $(echo "$linesCoverage > 20" | bc -l) )); then
	echo "----------------------------------------"
        echo "FAILED: Lines coverage is lower than 20%"
        echo "----------------------------------------"
        exit 1
else
        echo "------------------------------------------"
        echo "PASSED: Lines coverage is greater than 20%"
        echo "------------------------------------------"
fi

# Check if functions coverage is greater than 20%
functionsCoverage=$(echo "${coverageData[1]}" | sed 's/%//')
echo "Functions coverage is: $functionsCoverage %"
if ! (( $(echo "$functionsCoverage > 20" | bc -l) )); then
        echo "---------------------------------------------"
        echo "FAILED: Functions coverage is lower than 20%"
        echo "--------------------------------------------"
        exit 1
else
        echo "----------------------------------------------"
        echo "PASSED: Functions coverage is greater than 20%"
        echo "----------------------------------------------"
fi
