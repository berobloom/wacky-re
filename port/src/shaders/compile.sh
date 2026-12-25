#!/bin/sh
# Compiles the shaders to shaders.h, which is in the repository so that building the port takes no shader
# compiler. Run it after changing a shader; it needs glslangValidator (Ubuntu: glslang-tools).
set -e
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -r "$work"' EXIT
{
    echo "/* Made by compile.sh from screen.vert and screen.frag: SPIR-V. Don't edit. */"
    echo "#include <stdint.h>"
    for shader in screen.vert screen.frag; do
        name=$(echo "$shader" | tr . _)
        ${GLSLANG:-glslangValidator} -V --quiet --vn "$name" -o "$work/$name.h" "$shader" >&2
        echo
        grep -v '^[[:space:]]*//\|#pragma once' "$work/$name.h" | sed 's/^const/static const/; s/[[:space:]]*$//'
    done
} > "$work/shaders.h"
mv "$work/shaders.h" shaders.h
