set -e

rm -rf build
mkdir -p build/kernel
mkdir -p build/root/EFI/BOOT

python gen_font.py

gcc \
    -I/usr/include/efi -I/usr/include/efi/x86_64 -I/usr/include/efi/protocol \
    -fpic -ffreestanding -fno-stack-protector -fno-stack-check -fshort-wchar \
    -mno-red-zone -maccumulate-outgoing-args \
    -c "src/boot.c" -o "build/boot.o"

ld \
    -shared -Bsymbolic -L/usr/lib -T /usr/lib/elf_x86_64_efi.lds \
    /usr/lib/crt0-efi-x86_64.o build/boot.o -o build/boot.so \
    -lgnuefi -lefi

objcopy \
    -j .text -j .sdata -j .data -j .rodata -j .dynamic -j .dynsym \
    -j .rel -j .rela -j .rel.* -j .rela.* -j .reloc \
    --output-target efi-app-x86_64 --subsystem=10 \
    build/boot.so build/boot.efi

nasm -f elf64 src/kernel/entry.asm -o build/kernel/entry.o

gcc -c src/kernel/kernel.c -o build/kernel/kernel.o -ffreestanding -mno-red-zone -m64
gcc -c src/kernel/screen.c -o build/kernel/screen.o -ffreestanding -mno-red-zone -m64
gcc -c src/kernel/kb.c -o build/kernel/kb.o -ffreestanding -mno-red-zone -m64

ld -T kernel.ld -o build/kernel.bin build/kernel/* --oformat binary

cp build/boot.efi build/root/EFI/BOOT/BOOTX64.EFI

cp build/kernel.bin build/root/kernel.bin