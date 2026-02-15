#!/bin/bash
PROJECT_PATH=$(pwd)

SOURCE_FILES=$(find $PROJECT_PATH/src -type f \( -name "*.cpp" -or -name "*.hpp" -or -name "*.h" -or -name "*.c" \) | tr "\n" " ")

SOURCE_FILES+=$(find $PROJECT_PATH/include -type f \( -name "*.cpp" -or -name "*.hpp" -or -name "*.h" -or -name "*.c" \) | tr "\n" " ")

ERROR_FILE_FLAG=$PROJECT_PATH/clang_format_errors.txt


if [ "$1" == "format" ]; then
	CLANG_COMMAND=$(clang-format -i $SOURCE_FILES 2> ${ERROR_FILE_FLAG})
	echo "Running: clang-format $1 -n $SOURCE_FILES"
elif [ "$1" == "test" ]; then
	CLANG_COMMAND=$(clang-format -n $SOURCE_FILES 2> ${ERROR_FILE_FLAG})
	echo "Running: clang-format $1 -n $SOURCE_FILES"
else
	echo "Missing argument. Usage: <format> to run clang-format on all files, <test> to theck format on all files."
	exit 1
fi

if [ -s $ERROR_FILE_FLAG ]; then
	echo "Error: There are some files that are not formatted correctly"
        cat $ERROR_FILE_FLAG
	exit 1
else
        echo "All files are formatted correctly. Niiiceee"
	exit 0
fi
