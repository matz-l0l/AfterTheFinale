#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -c -O2 -Wall -Wextra -Werror -ffreestanding -fno-builtin -fno-stack-protector -fno-ident -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-merge-constants -mabi=ms -mno-red-zone -fno-pic -mcmodel=large AfterTheFinale.c -o atf.elf.o
python3 elf2coff.py atf.elf.o atf.obj
nm -u atf.elf.o | awk '{print $NF}' > imports.txt
printf '%s\n' GetTickCount64 MultiByteToWideChar GetPrivateProfileIntW WritePrivateProfileStringW > kernel_imports.txt
grep -Fxv -f kernel_imports.txt imports.txt > vice_imports.txt
for lib in ViceHook KERNEL32; do
 if [ "$lib" = ViceHook ]; then list=vice_imports.txt; else list=kernel_imports.txt; fi
 { printf 'LIBRARY %s.dll\nEXPORTS\n' "$lib"; cat "$list"; } > "$lib.def"
 while read -r name; do printf '.globl %s\n%s:\n ret\n' "$name" "$name"; done < "$list" > stub.s
 as --64 -o stub.elf.o stub.s
 python3 elf2coff.py stub.elf.o stub.obj
 # Import-symbol stubs only; output DLL not distributed.
 ld -mi386pep --dll --entry 0 --out-implib "lib$lib.a" -o "stub-$lib.dll" stub.obj "$lib.def"
done
ld -mi386pep --dll --entry DllMain --subsystem windows --dynamicbase --nxcompat --no-insert-timestamp -o AfterTheFinale.dll atf.obj libViceHook.a libKERNEL32.a
cp AfterTheFinale.dll AfterTheFinale.asi
