#!/usr/bin/env bash
# Batocera build: the 32-bit loader, its libraries and the 64-bit loader,
# the targets of the local `make bato`, in linuxloader-batocera.tar.gz.
# Built with the host gcc; the host glibc must not be newer than
# Batocera's (2.40 for v43), which the check below enforces.
set -euo pipefail

build=build-batocera
stage=linuxloader-batocera
max_glibc=${MAX_GLIBC:-2.40}

cmake -S . -B "$build"
cmake --build "$build" --parallel "$(nproc)" --target \
    linuxloader_exe linuxloader linuxloader_freebsd \
    segaapi kswapapi posixtime glew_gvr arcaderegistry \
    linuxloader64 loader64 \
    wmmt4_curl csneo_display

rm -rf "$stage"
mkdir -p "$stage"/ll-deps/fallback
cp -a "$build"/linuxloader "$build"/linuxloader.so "$build"/linuxloader_freebsd \
    "$build"/linuxloader64 "$build"/linuxloader64.so "$stage"/
# its own libraries, and those the host's 32-bit set may lack: searched before
# the game's (libs/linux_x86/ll-deps/README.md)
cp -a "$build"/libsegaapi.so "$build"/libkswapapi.so \
    "$build"/libposixtime.so "$build"/libposixtime.so.1 "$build"/libposixtime.so.2.4 \
    "$build"/libGLEW.so "$build"/libGLEW.so.1.3 \
    "$build"/libarcaderegistry.so "$build"/libarcaderegistry.so.1 \
    "$build"/libcurl.so.4 "$build"/libcsneo_display.so \
    libs/linux_x86/ll-deps/*.so* libs/linux_x86/ll-deps/*.copyright \
    libs/linux_x86/libssl.so.0.9.7 libs/linux_x86/libcrypto.so.0.9.7 "$stage"/ll-deps/
# libraries of the cabinets' systems: searched after a game's own copies
cp -a libs/linux_x86/ll-deps/fallback/*.so* "$stage"/ll-deps/fallback/
# (64-bit: no name in both, and the dynamic linker skips the other class)
cp -a libs/linux_x64/ll-deps/fallback/*.so* "$stage"/ll-deps/fallback/
# NVIDIA's Cg: 3.1 for the games that link it without their own copy (Let's Go
# Jungle!), 2.0 for the shaders the loader compiles (shaderPatches.c, findLibCg)
unzip -q -o libs/linux_x86/Cg-3.1.zip -d "$stage"/ll-deps/fallback
cp -a libs/linux_x86/libCg.so "$stage"/ll-deps/libCg2.so
# the cabinet's NVIDIA driver, which Hummer Extreme links by name: any library will do
ln -s ../libkswapapi.so "$stage"/ll-deps/fallback/libGLcore.so.1
ln -s ../libkswapapi.so "$stage"/ll-deps/fallback/libnvidia-tls.so.1
# Ghost Squad Evolution links it by name too, none of its functions called
ln -s libncursesw.so.5 "$stage"/ll-deps/fallback/libncurses.so.5

status=0
for f in "$stage"/* "$stage"/ll-deps/* "$stage"/ll-deps/fallback/*; do
    [[ -L $f || -d $f || $f == *.copyright ]] && continue
    need=$(objdump -T "$f" | { grep -o 'GLIBC_[0-9.]*' || true; } | sed 's/GLIBC_//' | sort -uV | tail -1)
    printf '%-40s GLIBC_%s\n' "${f#"$stage"/}" "$need"
    if [[ -n $need && $(printf '%s\n%s\n' "$need" "$max_glibc" | sort -V | tail -1) != "$max_glibc" ]]; then
        printf '%s needs GLIBC_%s, newer than %s\n' "$f" "$need" "$max_glibc" >&2
        status=1
    fi
done
[[ $status -eq 0 ]] || exit 1

tar -czf linuxloader-batocera.tar.gz -C "$stage" .
