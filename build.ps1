# 1. Clean old artifacts
Remove-Item -Force -ErrorAction SilentlyContinue boot.bin, kernel.bin, elymOS.img, *.obj

# 2. Assemble Stage 1 bootloader and Stage 2 kernel
nasm -f bin boot.asm -o boot.bin
nasm -f obj kernel.asm -o kernel.obj

# 3. Compile all four C modules
wcc -bt=dos -ms -0 -ecc -s -zl -zu -zq file_CLD.c "-fo=file_CLD.obj"
wcc -bt=dos -ms -0 -ecc -s -zl -zu -zq memory_BF.c "-fo=memory_BF.obj"
wcc -bt=dos -ms -0 -ecc -s -zl -zu -zq process_FCFS.c "-fo=process_FCFS.obj"
wcc -bt=dos -ms -0 -ecc -s -zl -zu -zq shell.c "-fo=shell.obj"

# 4. Link into flat binary starting at 0x0800:0x0000
wlink format raw bin name kernel.bin option "quiet,nodefaultlibs" order clname CODE clname CONST clname DATA clname BSS file "kernel.obj,file_CLD.obj,memory_BF.obj,process_FCFS.obj,shell.obj"

# 5. Pack boot.bin + kernel.bin into elymOS.img
$img  = New-Object byte[] (1440 * 1024)
$boot = [IO.File]::ReadAllBytes("$PWD\boot.bin")
$kern = [IO.File]::ReadAllBytes("$PWD\kernel.bin")
if ($kern.Length -gt (35 * 512)) { throw "Kernel too large: $($kern.Length) bytes" }
[Array]::Copy($boot, 0, $img, 0, $boot.Length)
[Array]::Copy($kern, 0, $img, 512, $kern.Length)
[IO.File]::WriteAllBytes("$PWD\elymOS.img", $img)

Write-Host "Build complete! Kernel size: $($kern.Length) bytes ($([math]::Ceiling($kern.Length / 512)) sectors)"
qemu-system-i386 -drive format=raw,file="$PWD\elymOS.img"