#!/bin/sh

# set -xeuo pipefail

CHIP_NAME=(
"NT98529"
)

for chip_name in ${CHIP_NAME[@]}
do
    make clean
    make CHIP=${chip_name} -j4
    cp ttyDemo ./release/${chip_name}_ttyDemo
done
