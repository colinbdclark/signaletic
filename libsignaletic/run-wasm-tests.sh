#!/bin/sh
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

# Run wasm tests
node $SCRIPT_DIR/build/wasm/run_tests.js
node $SCRIPT_DIR/build/wasm/run_json_tests.js

# Run the JavaScript bindings tests
node --test $SCRIPT_DIR/tests/test-design-bindings.js \
    $SCRIPT_DIR/tests/test-json-bindings.js \
    $SCRIPT_DIR/tests/test-oversampling-bindings.js \
    $SCRIPT_DIR/tests/test-spec-bindings.js
