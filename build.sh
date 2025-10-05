set -eu

declare -a POBJS=()

XENTRY=''
XTARGET='host'
XBOOT='limine'
XOUTPUT=''
XMAXJOB=$(nproc)

declare -a CFLAGS

while [ $# -gt 0 ]; do
    case "$1" in
        kernel) XENTRY="kernel" ;;
        clean) rm -rf obj-tmp ;;
        -T|-target) XTARGET="$2"; shift ;;
        -B|-boot) XBOOT="${2//[[:space:]]/}"; shift ;;
        -o|-output) XOUTPUT="${2//[[:space:]]/}"; shift ;;
        -json) declare XGENJSON=VALUE ;;
        -no-json) unset XGENJSON ;;
        -j) XMAXJOB="$2"; shift ;;
        -V|-verbose) XVERBOSE=VALUE ;;
        -Vno|-no-verbose) unset XVERBOSE ;;
        -add-cflags) CFLAGS+=($2); shift ;;
        -set-triple) XTRIPLE="$2"; shift ;;
        -h|--help)
            echo 'Usage: build.sh [entrypoint] [arguments]'
            echo ''
            echo 'Arguments:'
            echo '  -T, --target ARCH : Set the targeted architecture'
            echo '  -B, -boot PROTOCOL: Set the boot protocol to use'
            echo '  -o, --output FILE : Set the output file'
            echo '  -j                : Set max job'
            echo '  -json             : Generate a compile_commands.json for clangd usage'
            echo '  -no-json          : Disable JSON generation after it was enabled'
            echo '  -set-triple TRIPLE: Manually set the triple for cross-compilation'
            echo '  -add-cflags FLAGS : Add flags to the compiler'
            exit 0
            ;;
        *) echo "Unknown arg: $1" >&2; exit 1 ;;
    esac
    shift
done

[ -z "$XENTRY" ] && XENTRY="kernel"
MROOT="$(realpath "$XENTRY")"
MROOTPARENT="${MROOT%"/$(basename "$MROOT")"}"

verbose() {
    [ -v XVERBOSE ] && echo "$@"
}

verboseCall() {
    if [ -v XVERBOSE ]; then
        $@
    else
        $@
    fi
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
# MAPPING: For cross-compilation

declare -A MTRIPLEMAP=(
    [x86]='i686-elf'
    [x64]='x86_64-elf'
    [arm]='arm-none-eabi'
    [arm64]='aarch64-none-elf'
    [riscv]='riscv32-unknown-elf'
    [riscv64]='riscv64-unknown-elf'
    [loong64]='loongarch64-unknown-elf'
)

declare -A MLLDMAP=(
    [x86]='elf_i386'
    [x64]='elf_x86_64'
    [arm]='armelf'
    [arm64]='aarch64elf'
    [riscv]='elf32lriscv'
    [riscv64]='elf64lriscv'
    [loong64]='loongarch64'
)

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
# ALIASING: So that shit don't get more shitty

pmaparch() {
    local arch="${1//[[:space:]]/}"
    arch="${arch,,}"
    arch="${arch//-/_}"
    
    case "$1" in
        x86_64|x64|amd64|ia32e) echo "x64" ;;
        x86|i386|i486|i586|i686|ia32) echo "x86" ;;
        arm64|aarch64|armv8|armv9) echo "arm64" ;;
        arm|arm32|armv7|armv7l|armv8l) echo "arm" ;;
        riscv64) echo "riscv64" ;;
        risv) echo "riscv" ;;
        loong|loongarch|larch) echo "loong64" ;;
        *) echo "Error (pmaparch): unknown arch target: $XTARGET" >&2; exit 1 ;;
    esac
}

MHCPU="$(uname -m)"

# Get host if target is host
if [ "$XTARGET" = 'host' ]; then
    PHOST= 
    XTARGET="$MHCPU"
fi

MHCPU="$(pmaparch "$MHCPU")"
XTARGET="$(pmaparch "$XTARGET")"

case "$XTARGET" in
    x64) MARCH='x86_64'; MX86= ;;
    x86) MARCH='x86'; MX86= ;;
    arm64|arm|riscv64|riscv|loong64) MARCH="$XTARGET" ;;
esac

if [ -z "$XOUTPUT" ]; then XOUTPUT="$MROOTPARENT/build/aurealos-$XTARGET.iso"; fi
XOUTPUTRAW="${XOUTPUT%iso}raw"

if [ "$(echo "$XTARGET" | grep '64')" != "" ]; then M64= ; MBITS=64
else M32= ; MBITS=32; fi

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
# EXPORTED_UTILITIES: Utilities for actual builder

declare -A MPIDS=()
declare -a MSRCS=()

MCOMPILEDCOUNT=0
MCACHEDCOUNT=0

MCC="${CC:-}"
declare -a MCCFLAGS

MLD="${LD:-}"
declare -a MLDFLAGS

MMKISO="${MKISO:-}"

MDIRARCH="$MROOT/arch"
MDIRBOOT="$MROOT/boot"

mconfig() {
    local target="$XTRIPLE"
    local arch="$MARCH"
    local archDash="${arch//_/-}"
    local archUppercase="${XTARGET^^}"
    local archFlags=
    local root="$(basename "$MROOT")"

    case "$XTARGET" in
        x86|x64) archFlags='-mno-80387 -mno-mmx -mno-sse -mno-sse2' ;;
        arm|arm64) archFlags='-mfpu=none -mfloat-abi=soft' ;;
    esac

    local stash="$(date -u +%Y-%m-%dT%H:%M:%SZ)"

    MCFLAGS+=(-Wall -Wextra -Werror '-std=c17' -O2)
    MCFLAGS+=(-nostdlib -nodefaultlibs)
    MCFLAGS+=(-ffreestanding -fno-builtin)
    MCFLAGS+=(-fno-exceptions -fno-rtti)
    
    MCFLAGS+=("-m$MBITS" "-march=$archDash")
    MCFLAGS+=("-DBUILD_$archUppercase" "-DBUILD_${MBITS}BITS" "-DBUILD_STASH=\"$stash\"")
    MCFLAGS+=($archFlags "${CFLAGS[@]}")
    MCFLAGS+=(-I "$root/include/common" -I "$root/include/boot" -I "$root/include/arch")

    if [ "$MCC" = 'clang' ]; then
        if [ -v MX86 ]; then target="${target%elf}unknown-none-elf"; fi 
        MCFLAGS+=(-target "$target")
    fi

    MLDFLAGS+=(-nostdlib -static --gc-sections)
}

mcompile() {
    local file="$1"
    local srcDir="$2"
    local objDir="$3"
    local jsonDir="$4"
    if [[ -v XGENJSON ]]; then
        local -a jsonFlags=(-MJ "$jsonDir/$file.json")
        mkdir -p "$jsonDir"
    else local -a jsonFlags=(); fi

    mkdir -p "$objDir"
    echo "Compiling ${srcDir#"$MROOTPARENT/"}/$file"
    $MCC "${MCFLAGS[@]}" -c "$srcDir/$file" -o "$objDir/$file.o" "${jsonFlags[@]}"
}

mprocess() {
    local path="$1"
    local validator="$2"
    local localPath="${path##"$MROOTPARENT/"}"

    if [ -d "$path" ]; then
        # It is not a file
        for f in "$path"/*; do
            f="$(basename "$f")"
            if ! $validator "$path/$f"; then mprocess "$path/$f" "$validator"; fi
        done
    elif [[ "$path" == *.c ]]; then
        local file="$(basename "$localPath")"
        local srcDir="$(dirname "$localPath")"
        local objDir="$MROOTPARENT/obj-tmp/$srcDir"
        local jsonDir="$MROOTPARENT/json-tmp/$srcDir"
        srcDir="$MROOTPARENT/$srcDir"

        POBJS+=("$objDir/$file.o")

        # Skip if object is newer than source
        if [[ -f "$objDir/$file.o" && "$objDir/$file.o" -nt "$srcDir/$file" ]]; then
            MCACHEDCOUNT=$((MCACHEDCOUNT + 1))
            return
        fi

        mcompile "$file" "$srcDir" "$objDir" "$jsonDir" &
        local pid=$!
        local len="${#MSRCS[@]}"
        MPIDS[$pid]=$((len - 1))
        MSRCS+=("$localPath")
        MCOMPILEDCOUNT=$((MCOMPILEDCOUNT + 1))

        # If we hit the job cap, wait for *any* to finish
        if [ "$(jobs -rp | wc -l)" -ge "$XMAXJOB" ]; then
            for pid in "${!MPIDS[@]}"; do
                wait "$pid" || {
                    echo "Error: Failed to compile ${MSRCS[$MPIDS[$pid]]}"
                    kill "${MPIDS[@]}" 2>/dev/null
                    exit 1
                }
            done

            MPIDS=()
        fi
    fi
}

mlink() {
    # A little post-compilation clean up
    for pid in "${!MPIDS[@]}"; do
        wait "$pid" || {
            local index="${MPIDS[$pid]}"
            echo "Error: Failed to compile ${MSRCS[$index]}"
            kill "${MPIDS[@]}" 2>/dev/null
            exit 1
        }
    done

    echo "$MCOMPILEDCOUNT files are compiled. Used $MCACHEDCOUNT cached files."
    mjson

    # Actual linking
    if [ "$MCOMPILEDCOUNT" == "0" ] && [ -f "$XOUTPUTRAW" ]; then
        echo "Skipping linking, files are up to date."
        return
    fi

    mkdir -p "$(dirname "$XOUTPUTRAW")"
    $MLD "${MLDFLAGS[@]}" "${POBJS[@]}" -o "$XOUTPUTRAW"
}

mjson() {
    if [[ -v XGENJSON ]]; then
        echo "JDON"
        local PJSONOUT="compile_commands.json"
        local PJSONDIR="$MROOTPARENT/json-tmp"
        local content
        
        echo -n "[" > "$PJSONOUT"
        for file in "${MSRCS[@]}"; do
            echo "JSON FILE: $file"
            file="$PJSONDIR/$file.json"
            content="$(cat "$file")"
            PJSONENTRY=${content%','}
            if [[ -v PJSONFIRST ]]; then
                echo "," >> "$PJSONOUT"
            else
                PJSONFIRST=
                echo '' >> "$PJSONOUT"
            fi
            echo -n "   $PJSONENTRY" >> "$PJSONOUT"
        done
        echo "" >> "$PJSONOUT"
        echo -n "]" >> "$PJSONOUT"
    fi
}

export CFLAGS XBOOT XENTRY XMAXJOB XOUTPUT XOUTPUTRAW XTARGET XTRIPLE XVERBOSE
export MCC MCFLAGS MLD MLDFLAGS MPIDS MSRCS MMKISO MSUPPMKISOFS MSUPPXORRISO MROOT MDIRARCH MDIRBOOT MX86
export mtarget mconfig mcompile mprocess mlink

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
# COMPAT_TEST

if [ ! -v XTRIPLE ]; then
    XTRIPLE="${MTRIPLEMAP[$XTARGET]}"
fi

if [ -z "$MMKISO" ]; then
    if command -v xorriso > /dev/null 2>&1; then
        MMKISO='xorriso -as mkisofs'
        MSUPPXORRISO=
    elif command -v mkisofs > /dev/null 2>&1; then
        MSUPPMKISOFS=
    elif command -v genisoimage > /dev/null 2>&1; then
        MSUPPMKISOFS=
    else
        echo 'Error (mkiso): missing iso generator, none were found: xorriso, mkisofs, or genisoimage. Failed to create ISO image' >&2
        exit 1
    fi
fi

if [ -z "$MCC" ]; then
    if command -v clang > /dev/null 2>&1; then
        MCC='clang'
    elif [ ! -z XTRIPLE ]; then
        MCC="$XTRIPLE-gcc"
        if ! command -v "$MCC" > /dev/null 2>&1; then
            echo "Error (cc): missing gcc cross-compiler: \`$MCC\`. Unable to compile C file" >&2
            exit 1
        fi
    else
        echo 'Error (cc): missing compiler, none were found: clang, prefixed gcc. Unable to compile C file' >&2
        exit 1
    fi
fi

if [ -z "$MLD" ]; then
    if command -v lld > /dev/null 2>&1; then
        if command -v ld.lld > /dev/null 2>&1; then
            MLD="ld.lld"
        else
            echo "Error (ld): you somehow have lld but not the ld.lld variants which is what needed..." >&2
            exit 1
        fi
    elif [ ! -z XTRIPLE ]; then
        MLD="$XTRIPLE-ld"
        if ! command -v "$MLD" > /dev/null 2>&1; then
            echo "Error (ld): missing ld cross-linker: \`$MLD\`. Unable to compile link the files" >&2
            exit 1
        fi
    else
        echo 'Error (ld): missing linker, none were found: ld.lld, prefixed ld. Unable to compile link the files' >&2
        exit 1
    fi
fi

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
# MAIN: Calls the actual builder

mkdir -p obj-tmp

case "$XENTRY" in
    kernel)
        MCFLAGS+=('-mcmodel=kernel' -fno-pic -fno-pie)
        MLDFLAGS+=(-m "${MLLDMAP[$XTARGET]}" -z 'max-page-size=0x1000')
        case "$XBOOT" in
            limine) RLIMINE= ; . ./kernel/build-variants/build-limine.sh ;;
            multiboot2|stivale2|grub2|uefi|bios) echo "Boot target '$XBOOT' is known but is not yet supported"; exit 1 ;;
            *) echo "Unknown boot target '$XBOOT'" >&2; exit 1 ;;
        esac
esac

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
# JSON GEN: MERGE

if [[ -v RLIMINE ]]; then build_limine; fi

echo "DONE! To execute using QEMU:"
echo "    qemu-system-${MARCH} -cdrom '${XOUTPUT#"$MROOTPARENT/"}' -serial stdio -icount shift=3,align=off,sleep=on"