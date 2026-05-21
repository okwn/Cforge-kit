#!/bin/bash
# Example: cfk inspect - Analyze current project

echo "=== Project Inspection ==="
cfk inspect

echo ""
echo "=== JSON Output ==="
cfk inspect --json | jq '{language, buildSystem, healthScore, recommendations}'