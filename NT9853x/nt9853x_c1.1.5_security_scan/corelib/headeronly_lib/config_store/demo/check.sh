#!/bin/bash

#echo "hahah"
#TARGET=../luxv_ddns/test

compile()
{
    make clean TARGET=$1; make TARGET=$1 PLATFORM=$2 
    #touch $1
    echo; echo;
    if [ ! -e $1 ];then
        echo "$2 compile error, please check!"
        echo; echo;
        exit
    else
        echo "$2 compile OK"
        echo; echo;
    fi
}

#echo $#
if [ $# -ne 1 ];then
    echo;
    echo "Specify the name of the object file to detect successful compilation!"
    echo "eg: ./check test"
    echo;
    exit
fi

compile $1 V100
compile $1 V200
compile $1 V300A7
compile $1 V300A9
compile $1 V310
compile $1 V400
compile $1 V500A7
compile $1 V500A9
compile $1 V510
compile $1 X200
compile $1


echo "All is ok, go go go!"
echo; echo;
exit