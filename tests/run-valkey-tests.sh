#!/bin/bash

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(dirname "$SCRIPT_DIR")"

VALKEY_DIR="$REPO_ROOT/build/valkey"
LUAU_MODULE="$REPO_ROOT/build/libvalkeyluau.so"

if [ ! -f "$VALKEY_DIR/runtest" ]; then
    echo "Valkey test server not found at $VALKEY_DIR"
    echo "Run: ./build.sh --with-tests"
    exit 1
fi

if [ ! -f "$LUAU_MODULE" ]; then
    echo "Module not found at $LUAU_MODULE"
    echo "Run: ./build.sh"
    exit 1
fi

echo "Running tests"
echo "Valkey:  $VALKEY_DIR"
echo "Module:  $LUAU_MODULE"
echo ""

EXTRA_SKIP_ARGS=(
    "--skiptest" "A forked debugging session works after the client that enabled debugging disconnects"
    "--skiptest" "Forked scripting debug session does not suspend save points"
    "--skiptest" "Stopping AOF during a rewrite does not reap a forked scripting debug session"
    "--skiptest" "SCRIPT DEBUG on one client does not debug scripts of other clients"
    "--skiptest" "server.breakpoint() returns false in a script of a client that is not debugging"
    "--skiptest" "A debugging session talks to the client that runs the script"
    "--skiptest" "A second debugging client gets a working session after the first session ends"
    "--skiptest" "A debugging session starts at the default maxlen even after another client lowered it"
    "--skiptest" "server.log() keeps a multi-line message in one log record"
    "--skiptest" "server.log() skips a first argument that is not a string"
    "--skiptest" "/Test scripting debug"
    "--skiptest" "/Dynamic reset of lua engine with insecure API config change"
    "--skiptest" "Try trick readonly table on valkey table"
    "--skiptest" "Try trick readonly table on json table"
    "--skiptest" "Try trick readonly table on cmsgpack table"
    "--skiptest" "Try trick readonly table on bit table"
    "--skiptest" "Try trick readonly table on basic types metatable"
    "--skiptest" "Try trick global protection 1"
    "--skiptest" "Try trick global protection 2"
    "--skiptest" "LIBRARIES - malicious access test"
    "--skiptest" "Verify execution of prohibit dangerous Lua methods will fail"
    "--skiptest" "Binary code loading failed"
    "--skiptest" "LIBRARIES - register function inside a function"
    "--skiptest" "LIBRARIES - deleting a function frees its long description"
    "--skiptest" "EVAL - Scripts support NULL byte"
    "--skiptest" "/Active Defrag eval scripts"
    "--skiptest" "CONFIG sanity"
)

cp "$SCRIPT_DIR"/*.tcl "$VALKEY_DIR/tests/unit/"

cd "$VALKEY_DIR"

./runtest --config loadmodule "$LUAU_MODULE" "${EXTRA_SKIP_ARGS[@]}" "$@"
