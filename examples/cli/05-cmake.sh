#!/bin/bash
# Example: cfk cmake - Generate CMake configuration

echo "=== Generate CMake Configuration ==="
cfk cmake --project-name mylib --language cpp

echo ""
echo "=== JSON Output ==="
cfk cmake --project-name mylib --language cpp --json | jq '.files | keys'