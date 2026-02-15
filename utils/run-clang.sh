#!/bin/bash

# Path to the root directory from where the search will begin
ROOT_DIRECTORY="${PWD}"

# List of directories that will be allowed access
ALLOWED_DIRECTORIES=("src" "include" "lib" "tests" "critical" "emergency" "cannyEdgeFilter" "unit")

# Command to execute for formatting .cpp and .hpp files
COMMAND="clang-format -i"

# Function to traverse directories and execute the command on .cpp and .hpp files
traverse_directories() {
  local current_directory="$1"

  # Change to the current directory
  cd "$current_directory" || exit

  # Iterate over all files and directories in the current directory
  for file in *; do
    if [ -d "$file" ]; then
      # Check if the current directory is allowed
      if [[ " ${ALLOWED_DIRECTORIES[@]} " =~ " $file " ]]; then
        # If it is an allowed directory, traverse recursively
        traverse_directories "$file"
      fi
    elif [ -f "$file" ]; then
      # If it is a file, check if it ends in .cpp or .hpp
      if [[ "$file" == *.cpp || "$file" == *.hpp ]]; then
        # Execute the command on the file
        echo -e "Formatting file: $file...\n"
        $COMMAND "$file"
      fi
    fi
  done

  # Return to the parent directory
  cd ..
}

# Start the traversal process from the root directory
traverse_directories "$ROOT_DIRECTORY"
