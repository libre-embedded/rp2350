#!/bin/bash

TOOLCHAIN=arm-picolibc-eabi
test $TOOLCHAIN

TARGET=rp2350
test $TARGET

APP=test_file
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
