#!/bin/bash
# Example: cfk scaffold - Create project scaffold (dry-run)

TEMPLATE="cpp-library"
TARGET="./demo-project"

echo "=== Dry-run Scaffold (no files written) ==="
cfk scaffold --template $TEMPLATE --target $TARGET

echo ""
echo "=== Now actually create the scaffold ==="
cfk scaffold --template $TEMPLATE --target $TARGET --write

echo ""
echo "=== Inspect the generated project ==="
cd $TARGET && cfk inspect