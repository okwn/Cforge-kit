#!/bin/bash
# Example: cfk recommend - Get C++ stack recommendations

echo "=== C++ Library Stack Recommendation ==="
cfk recommend --language cpp --project-type library --platforms linux,macos,windows

echo ""
echo "=== JSON Output ==="
cfk recommend --language cpp --project-type library --platforms linux,windows --json | jq .