#!/bin/bash
# Example: cfk rules - List rule packs

echo "=== Available Rule Packs ==="
cfk rules

echo ""
echo "=== Filter by Category ==="
cfk rules --category clang-tidy --json | jq .