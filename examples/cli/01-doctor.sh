#!/bin/bash
# Example: cfk doctor - Check development environment

echo "=== Checking CForge Kit Development Environment ==="
cfk doctor

echo ""
echo "=== JSON Output ==="
cfk doctor --json | jq .