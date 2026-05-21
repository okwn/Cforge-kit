#!/bin/bash
# Example: cfk analysis-plan - Get static analysis plan

echo "=== Static Analysis Plan ==="
cfk analysis-plan --path . --tools clang-tidy,cppcheck

echo ""
echo "=== JSON Output ==="
cfk analysis-plan --path . --json | jq '.plan | keys'