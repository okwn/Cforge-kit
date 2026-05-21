#!/bin/bash
# Example: cfk templates - List available templates

echo "=== Available Templates ==="
cfk templates

echo ""
echo "=== JSON Output ==="
cfk templates --json | jq '.templates[] | .name'