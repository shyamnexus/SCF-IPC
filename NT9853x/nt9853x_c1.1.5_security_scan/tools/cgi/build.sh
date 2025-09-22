#!/bin/bash

#blacklist="lib_x86 lib_v200"

#if [[ $blacklist =~ $lib_dir ]]
#then
#	echo ignore platform $lib_dir !
#	exit 0
#fi


#PROJECT_OUTPUT_ROOT=$PWD/../../opensource_output
PROJECT_OUTPUT_ROOT=/home/public/opensource/opensource_output
PROJECT_ROOT=$PROJECT_OUTPUT_ROOT/cmd-executor/bin

smart_lib_dir=$PROJECT_OUTPUT_ROOT/smartmontools/smartmontools-7.1
compiler_prefix=${compiler%?}

CPpath2=$PWD/../../private_components/common/others/CHIP_SC338Q_64M/tutk_ipc
CPpath=$PWD/../../private_components/common/others/CHIP_SC30KQ_128M/tutk_ipc

make clean
make -j8 HOST_FLAG=$compiler_prefix SMART_LIB_DIR=$smart_lib_dir RELEASE_DIR=$PROJECT_ROOT
sleep 1

chmod 777 cgi
mv cgi ipc_cgi
cp ./ipc_cgi $CPpath 
cp ./ipc_cgi $CPpath2
 
exit 0