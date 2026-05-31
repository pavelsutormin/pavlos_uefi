set -e

./build.sh

qemu-system-x86_64 \
	-m 1G \
	-drive if=pflash,format=raw,readonly=on,file=/usr/share/edk2/x64/OVMF_CODE.4m.fd \
	-drive format=raw,file=fat:rw:build/root \
	-net none
