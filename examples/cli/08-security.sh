#!/bin/bash
# Example: cfk security-plan - Get security review checklist

echo "=== Security Review Plan for C++ ==="
cfk security-plan --language cpp

echo ""
echo "=== JSON Output ==="
cfk security-plan --language cpp --json | jq '.plan.categories[].name'