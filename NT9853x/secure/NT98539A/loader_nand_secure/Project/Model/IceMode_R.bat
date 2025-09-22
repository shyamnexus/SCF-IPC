@echo off
set CurrentDIR=%CD%
pushd C:\Program Files (x86)\teraterm
ttpmacro.exe /V %CurrentDIR%\IceMode.ttl
popd
set OLD_PATH=%PATH%
PATH=C:\NMake;%PATH%
rem start sde-insight --command=init_IceMode.gdb %CurrentDIR%/Loader636_Data/Release/Loader636.axf
PATH=%OLD_PATH%
set CurrentDIR=
set OLD_PATH=