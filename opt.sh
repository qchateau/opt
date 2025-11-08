#!/bin/bash

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd $SCRIPT_DIR

f=$1
shift
../llvm-project/build/bin/clang++ -O0 -S -emit-llvm $f -o $f.ll
sed -i 's/optnone//g' $f.ll
sed -i 's/noinline//g' $f.ll
../llvm-project/build/bin/opt -S $f.ll -o $f.opt.ll "${@}"
