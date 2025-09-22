#!/bin/bash

/opt/ivot/gcc-linaro-6.4.1-2018.05-x86_64_arm-eabi/bin/arm-eabi-gdb -ex "target remote 172.20.70.172:3333" ./Loader530_Data/Release/Loader530.axf