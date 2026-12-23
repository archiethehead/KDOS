@echo off
setlocal enabledelayedexpansion

set "NORUN=false"
set "KEEPINT=false"

:args
if "%~1"=="" goto main

if /i "%~1"=="-n" (

    set "NORUN=true"

)

if /i "%~1"=="--norun" (

    set "NORUN=true"

)

if /i "%~1"=="-k" (

    set "KEEPINT=true"

)

if /i "%~1"=="--keepint" (

    set "KEEPINT=true"

)

shift
goto args


:main
if not exist build\ (
    mkdir build
)

nasm -f bin ./KDOS/boot.asm -o ./build/boot.bin || goto :exit
nasm -f obj ./KDOS/kernel/kernel-entry.asm -o ./build/kernel-entry.obj || goto :exit
wcl -q -za99 -c -0 -r -i=./KDOS/common -i=./KDOS/kernel/include -i=./KDOS/kernel/assets -d0 -ms -s -wx -zl ./KDOS/kernel/source/arg.c ./KDOS/kernel/source/time.c ./KDOS/kernel/source/video.c ./KDOS/kernel/source/console-io.c ./KDOS/kernel/source/disk.c ./KDOS/kernel/source/memory.c ./KDOS/kernel/source/shell.c ./KDOS/kernel/kernel.c -fo=./build/|| goto :exit
wlink DISABLE 1014 OPTION QUIET FILE ./build/kernel-entry.obj,./build/arg.obj,./build/time.obj,./build/video.obj,./build/disk.obj,./build/memory.obj,./build/console-io.obj,./build/shell.obj,./build/kernel.obj library 'C:\Program Files\WATCOM\lib286\dos\clibs.lib' FORMAT RAW BIN NAME ./build/kernel.bin OPTION NODEFAULTLIBS, START=_cstart_ || goto :exit

wcc -q -za99 -0 -r -i=./KDOS/common -i=./KDOS/kernel/include -i=./KDOS/kernel/assets -d0 -ml -s -wx -zl ./KDOS/programs/one.c -fo=./build/one.obj|| goto :exit
wlink OPTION VERBOSE DISABLE 1014 OPTION QUIET FILE ./build/one.obj library 'C:\Program Files\WATCOM\lib286\dos\clibs.lib' FORMAT RAW BIN NAME ./build/one.bin OPTION NODEFAULTLIBS, START=init_ || goto :exit

"Build Tool" || goto :exit

if "%NORUN%"=="false" (

    qemu-system-x86_64 -d int,cpu_reset -D qemu.log -boot c -drive file=build/KDOS.img,format=raw

)

:exit

if "%KEEPINT%"=="false" (

    if exist *.err (
        
        del *.err

    )

    cd build

    if exist *.obj (

        del *.obj

    )

    if exist *.i (

        del *.i

    )

    if exist *.bin (

        del *.bin

    )

)

cd ..

set /p input = PRESS ANYTHING EXIT SCRIPT