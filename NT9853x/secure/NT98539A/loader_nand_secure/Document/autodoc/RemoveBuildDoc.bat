@echo off

echo.
echo -----------------------------------------------------------------
echo Remove build directory
echo -----------------------------------------------------------------
echo.

del Log_*.txt /f/q
rd /s/q Library
rd /s/q CHM