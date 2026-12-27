@echo off
pushd "%~dp0"
pulse.exe samples\greenhouse.csv samples\probe.csv 3
echo.
echo Compare the result at threshold 5:
pulse.exe samples\greenhouse.csv samples\probe.csv 5
popd
pause
