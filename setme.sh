#!/bin/bash

TOOLCHAIN=riscv32-picolibc-elf
test $TOOLCHAIN

TARGET=rp2350
test $TARGET

APP=blinky_periodic
test $APP

source ./.env

# GDB=./toolchains/$TOOLCHAIN/bin/$TOOLCHAIN-gdb
# GDB=gdb
GDB=gdb-multiarch
test $GDB

APP_ELF=./build/$TARGET/apps/$APP.elf
test $APP_ELF

set -e
set -x
