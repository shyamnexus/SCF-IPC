@echo off
set CurrentDIR=%CD%
arm-eabi-gdb --command=init_IceMode.gdb Loader538_Data\Release\Loader538.axf



