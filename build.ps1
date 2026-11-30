# build.ps1 - Builds elymOS.img (NASM + Open Watcom 16-bit C) and runs QEMU
$ErrorActionPreference = "Stop"

# Assemble bootloader and kernel
nasm -f bin boot.asm -o boot.bin
nasm -f obj kernel.asm -o kernel.obj

# Compile C modules (16-bit small model, cdecl, no DOS runtime)
wcc -bt=dos -ms -0 -ecc -s -zl -zq file_CLD.c -fo=file_CLD.obj
wcc -bt=dos -ms -0 -ecc -s -zl -zq mem_BF.c -fo=mem_BF.obj

# Link into flat binary (kernel.obj first so 'start' sits at 0x0800:0x0000)
wlink format raw bin name kernel.bin `
    option quiet, nodefaultlibs `
    order clname CODE clname DATA `
    file kernel.obj, file_CLD.obj, mem_BF.obj

# Pack boot.bin (sector 1) + kernel.bin (sector 2+) into a 1.44 MB raw image
$img  = New-Object byte[] (1440 * 1024)
$boot = [IO.File]::ReadAllBytes("boot.bin")
$kern = [IO.File]::ReadAllBytes("kernel.bin")
[Array]::Copy($boot, 0, $img, 0, $boot.Length)
[Array]::Copy($kern, 0, $img, 512, $kern.Length)
[IO.File]::WriteAllBytes("elymOS.img", $img)

Write-Host "Built elymOS.img (kernel size: $($kern.Length) bytes)"
qemu-system-i386 -drive format=raw,file=elymOS.img