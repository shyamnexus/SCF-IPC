#!/bin/sh

# set -xeuo pipefail

CHIP_NAME=(
"NT98529" "SC30KQ_128M" "NT98566" "NT98525" "NT98529" "NT98528" "SC369G" "SC339G_128M" "AX620" "SC379G_128M_DOME" "SC379G_THERMAL" "NT98539"
)

for chip_name in ${CHIP_NAME[@]}
do
    make clean
    make CHIP=${chip_name} -j4
    cp blockDetect ./release/${chip_name}_blockDetect
done
