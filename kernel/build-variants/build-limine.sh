makeiso() {
    if [ "$MCOMPILEDCOUNT" == "0" ] && [ -f "$XOUTPUT" ]; then
        echo "Skipping ISO building, files are up to date."
        return
    fi

    mkdir -p "$(dirname "$XOUTPUT")"
    local cmd=

    # -R: Rock Ridge extension. Linux/Unix kernels & tools benefit from this
    # -r: forces all files to be owned by root:root (0:0) in the ISO
    # -J: Joliet extension. Add Windows compatibility, without this, Windows sees truncated 8.3 filenames
    cmd="$MMKISO -R -r -J"

    # BIOS Bootable
    cmd="$cmd -b boot/limine/limine-bios-cd.bin"

    # -no-emul-boot: required for a proper bootloader
    cmd="$cmd -no-emul-boot -boot-load-size 4 -boot-info-table"

    # Only xorriso supports EFI
    if [ -v MSUPPXORRISO ]; then
        cmd="$cmd --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image --protective-msdos-label"
    fi

    # Input dir and output file
    cmd="$cmd iso_root/limine"
    cp "$XOUTPUTRAW" "iso_root/limine/boot/aureal"

    $cmd -o "$XOUTPUT" 2> /dev/null
    limine bios-install "$XOUTPUT" 2> /dev/null
}

limine_validate_file() {
    local path="$1"

    if [[ $path == "$MDIRARCH"/* && $path != "$MDIRARCH"/*/** ]]; then
        local arch="$(basename "$path")"
        
        if [[ "$arch" == "x86" && -v MX86 ]]; then return 1; fi
        if [[ "$arch" != "$XTARGET" ]]; then return 0; fi
    elif [[ $path == "$MDIRBOOT"/* && $path != "$MDIRBOOT"/*/** ]]; then
        local protocol="$(basename "$path")"
        if [[ "$protocol" != "$XBOOT" ]]; then return 0; fi
    fi
    
    return 1
}

build_limine() {
    mconfig
    mprocess "$MROOT/src" 'limine_validate_file'

    MLDFLAGS+=(-T "$MROOTPARENT/$XENTRY/src/boot/limine/linkerscript/${XTARGET}.ld")

    mlink
    makeiso
}