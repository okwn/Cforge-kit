#!/bin/bash
# Example: cfk explain-diagnostic - Explain compiler errors

echo "=== Explain Segmentation Fault ==="
cfk explain-diagnostic --diagnostic "segmentation fault" --language c

echo ""
echo "=== Explain Undefined Reference ==="
cfk explain-diagnostic --diagnostic "undefined reference to main" --compiler gcc --language c