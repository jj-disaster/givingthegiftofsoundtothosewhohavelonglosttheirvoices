#!/usr/bin/env bash
# Fetch the JUCE 5.4.7 Emscripten fork used by the browser build and apply the
# small compatibility patches needed by modern Emscripten/Clang.
#
# Set JUCE_EMSCRIPTEN_DIR to use an existing checkout instead of cloning here.
set -euo pipefail

cd "$(dirname "$0")"

JUCE_DIR="${JUCE_EMSCRIPTEN_DIR:-third_party/JUCE}"

if [ ! -d "$JUCE_DIR/modules" ]; then
    echo "Cloning Dreamtonics/juce_emscripten into $JUCE_DIR ..."
    mkdir -p "$(dirname "$JUCE_DIR")"
    git clone --depth 1 https://github.com/Dreamtonics/juce_emscripten.git "$JUCE_DIR"
fi

shopt -s nullglob
patches=(patches/*.patch)
shopt -u nullglob

if [ ${#patches[@]} -eq 0 ]; then
    echo "No patches found in patches/."
else
    # The JUCE checkout is a build dependency we manage. If it carries changes
    # from an older revision of this script (so a patch neither applies nor
    # reverses cleanly), discard tracked changes so the full set can be
    # applied from a known state.
    for patch in "${patches[@]}"; do
        patch_path="$PWD/$patch"
        if ! git -C "$JUCE_DIR" apply --reverse --check "$patch_path" >/dev/null 2>&1 \
           && ! git -C "$JUCE_DIR" apply --check "$patch_path" >/dev/null 2>&1; then
            echo "Resetting $JUCE_DIR to a clean checkout"
            git -C "$JUCE_DIR" checkout -- .
            break
        fi
    done

    for patch in "${patches[@]}"; do
        patch_path="$PWD/$patch"
        if git -C "$JUCE_DIR" apply --reverse --check "$patch_path" >/dev/null 2>&1; then
            echo "Already applied: $(basename "$patch")"
        else
            echo "Applying $(basename "$patch")"
            git -C "$JUCE_DIR" apply "$patch_path"
        fi
    done
fi

echo "JUCE web fork ready at $JUCE_DIR"
