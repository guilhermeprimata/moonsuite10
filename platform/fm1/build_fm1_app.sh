#!/bin/sh
# Build MOONSUITE 10 (10-IN-1) Firmware for M-VAVE FM-1 (build/moonsuite10.fwsc, FM-1_725)
set -e

TC="${JIELI_TOOLCHAIN:?JIELI_TOOLCHAIN must point at the JieLi Linux x86-64 toolchain}"
SDK="${AC79_SDK:?AC79_SDK must point at the JieLi AC79 SDK checkout}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BSP="$ROOT/third_party/felucca-bsp"
OUT="$ROOT/build/fm1"
rm -rf "$OUT"
mkdir -p "$OUT"

CC="$TC/pi32v2/bin/clang -target pi32v2"
CFLAGS_CORE="-Os -mcpu=r3 -mfprev1 -ffp-contract=off -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Werror"
CFLAGS_DSP="-Os -mcpu=r3 -mfprev1 -ffp-contract=off -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Werror"
CFLAGS_HAL="-Os -mcpu=r3 -mfprev1 -ffp-contract=off -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Wno-unused-function"

echo "[1/6] Assembling BSP startup & IRQ vectors..."
$CC -c "$BSP/chip/crt0.S" -o "$OUT/crt0.o"
$CC -c "$BSP/chip/fm1_vec.S" -o "$OUT/vec.o"
$CC -c "$BSP/chip/fm1_isr.S" -o "$OUT/isr.o"
OBJS="$OUT/crt0.o $OUT/vec.o $OUT/isr.o"

echo "[2/6] Compiling 10 isolated instrument cores..."
INC_COMMON="-I$ROOT/platform/fm1/include -I$ROOT/hal"

for entry in "moontechno:mtn:MTN:std" "moonhouse:mhs:MHS:std" "moondnb:mnb:MNB:std" "moonambient:mab:MAB:std" "moonacid:mna:MNA:acid" "moonhop:mhp:MHP:std" "moontrap:mtr:MTR:std" "moondub:mdb:MDB:std" "moonwave:mwv:MWV:std" "moonchip:mch:MCH:std"; do
    slug="$(echo "$entry" | cut -d: -f1)"
    pre="$(echo "$entry" | cut -d: -f2)"
    PRE="$(echo "$entry" | cut -d: -f3)"
    kind="$(echo "$entry" | cut -d: -f4)"
    INC_C="$INC_COMMON -I$ROOT/cores/$slug/include"
    if [ "$kind" = "acid" ]; then
        INC_C="$INC_C -I$ROOT/cores/$slug/dsp -I$ROOT/cores/$slug/ui"
    fi
    for src in $(find "$ROOT/cores/$slug" -name '*.c' | sort); do
        base="$(basename "$src" .c)"
        obj="$OUT/${pre}_${base}.o"
        case "$base" in
            *_dsp*|*_filter|*_env|*_osc|*_sat|*_smooth|*_noise|*_acid|*_rave_hi|*_drums|*_bass|*_mid_hi|*_fx|*_chop|*_seq|*_engine)
                $CC $CFLAGS_DSP -D${PRE}_TARGET_FM1=1 $INC_C -c "$src" -o "$obj" ;;
            *)
                $CC $CFLAGS_CORE -D${PRE}_TARGET_FM1=1 $INC_C -c "$src" -o "$obj" ;;
        esac
        OBJS="$OBJS $obj"
    done
done

echo "[3/6] Compiling MOONSUITE 10 core, launcher & FM-1 HAL..."
INC_MS="$INC_COMMON -I$ROOT/core/include -I"$ROOT/cores/moontechno/include" -I"$ROOT/cores/moonhouse/include" -I"$ROOT/cores/moondnb/include" -I"$ROOT/cores/moonambient/include" -I"$ROOT/cores/moonacid/include" -I"$ROOT/cores/moonacid/dsp" -I"$ROOT/cores/moonhop/include" -I"$ROOT/cores/moontrap/include" -I"$ROOT/cores/moondub/include" -I"$ROOT/cores/moonwave/include" -I"$ROOT/cores/moonchip/include""
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/core/ms_app.c" -o "$OUT/ms_app.o"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/core/ms_launcher.c" -o "$OUT/ms_launcher.o"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/core/ms_mixlog.c" -o "$OUT/ms_mixlog.o"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/platform/fm1/fm1_libc_math.c" -o "$OUT/fm1_libc_math.o"
$CC $CFLAGS_HAL  $INC_MS -I"$BSP/chip" -I"$BSP/boards/fm1" -c "$ROOT/platform/fm1/ms_hal_fm1.c" -o "$OUT/ms_hal_fm1.o"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/platform/fm1/main_fm1.c" -o "$OUT/main_fm1.o"
OBJS="$OBJS $OUT/ms_app.o $OUT/ms_launcher.o $OUT/ms_mixlog.o $OUT/fm1_libc_math.o $OUT/ms_hal_fm1.o $OUT/main_fm1.o"

echo "[4/6] Linking moonsuite10.elf & auditing symbols / mul64+ld16..."
"$TC/pi32v2/bin/ld" --gc-sections -e _start -T "$ROOT/platform/fm1/app.ld" $OBJS -o "$OUT/moonsuite10.elf"
"$TC/common/bin/objdump" -h "$OUT/moonsuite10.elf"
"$TC/common/bin/objcopy" -O binary -j .text     "$OUT/moonsuite10.elf" "$OUT/text.bin"
"$TC/common/bin/objcopy" -O binary -j .data     "$OUT/moonsuite10.elf" "$OUT/data.bin"
"$TC/common/bin/objcopy" -O binary -j .ram_text "$OUT/moonsuite10.elf" "$OUT/rt.bin"

python3 - "$TC" "$OUT" "$OUT/moonsuite10.bin" <<'PY'
import re, subprocess, sys
tc, out, dest = sys.argv[1:]
elf = dest[:-4] + ".elf"
syms = subprocess.run([f"{tc}/common/bin/objdump", "-t", elf], capture_output=True, text=True, check=True).stdout
for bad in ("__adddf3", "__subdf3", "__muldf3", "__divdf3", "__extendsfdf2", "__truncdfsf2"):
    assert bad not in syms, f"unexpected soft-double symbol: {bad}"
dis = subprocess.run([f"{tc}/common/bin/objdump", "-d", "-mcpu=r3", elf], capture_output=True, text=True, check=True).stdout
cur_fn = None; has_m = False; has_l = False; bad_fns = []
for line in dis.splitlines():
    m = re.match(r"^[0-9a-f]+ <([^>]+)>:", line)
    if m:
        if cur_fn and has_m and has_l: bad_fns.append(cur_fn)
        cur_fn = m.group(1); has_m = False; has_l = False
    elif cur_fn:
        if "mul64" in line: has_m = True
        if "ld16" in line: has_l = True
if cur_fn and has_m and has_l: bad_fns.append(cur_fn)
assert not bad_fns, f"mul64+ld16 co-occurrence: {bad_fns}"
print("Audit OK: 0 soft-double symbols, 0 mul64+ld16 functions")
def sym(name):
    m = re.search(rf"^([0-9a-f]+) .*\s{re.escape(name)}$", syms, re.M)
    assert m, f"missing symbol: {name}"
    return int(m.group(1), 16)
load = sym("_data_load"); rt_load = sym("_rt_load"); start = sym("_start")
data_start = sym("_data_start"); data_end = sym("_data_end")
bss_start = sym("_bss_start"); bss_end = sym("_bss_end")
assert start == 0x02000120, f"unexpected _start: {hex(start)}"
img = bytearray(open(f"{out}/text.bin", "rb").read())
data = open(f"{out}/data.bin", "rb").read()
rt = open(f"{out}/rt.bin", "rb").read()
for at, part in sorted([(rt_load, rt), (load, data)]):
    if part:
        assert at - 0x02000120 >= len(img), f"sections overlap at {hex(at)} vs {len(img)}"
        img += b"\xff" * (at - 0x02000120 - len(img)) + part
img += b"\xff" * (-len(img) % 4)
open(dest, "wb").write(img)
ram_used = (data_end - data_start) + (bss_end - bss_start)
print(f"moonsuite10.bin (XIP Flash): {len(img)} bytes / 581564 max ({len(img)*100.0/581564.0:.1f}%)")
print(f"moonsuite10.elf (Static SRAM): {ram_used} bytes / 442368 max ({ram_used*100.0/442368.0:.1f}%)")
assert len(img) <= 581564, f"Flash image too large: {len(img)}"
assert ram_used <= 442368, f"SRAM usage too high: {ram_used}"
PY

echo "[5/6] Building felucca-bsp update loader..."
$CC -c "$BSP/loader/crt0_ldr.S" -o "$OUT/crt0_ldr.o"
$CC -Os -ffunction-sections -fno-builtin -DLDR_SLOT_SWITCH=1 -Wall -Wno-unused-function -I"$BSP/chip" -I"$BSP/boards/fm1" -I"$BSP/loader" -c "$BSP/loader/loader.c" -o "$OUT/loader.o"
"$TC/pi32v2/bin/ld" --gc-sections -e _start -T "$BSP/loader/loader.ld" "$OUT/crt0_ldr.o" "$OUT/loader.o" -o "$OUT/loader.elf"
"$TC/common/bin/objcopy" -O binary -j .text "$OUT/loader.elf" "$OUT/loader.bin"
python3 "$ROOT/tools/pack_ota.py" "$OUT/loader.bin" "$OUT/ota.bin"

echo "[6/6] Packaging build/moonsuite10.fwsc (FM-1_725)..."
AC79_SDK="$SDK" python3 "$BSP/tools/fm1pkg.py" "$OUT/moonsuite10.bin" "$OUT/ota.bin" "$ROOT/build/moonsuite10.fwsc" --product FM-1_725
cp "$OUT/moonsuite10.bin" "$ROOT/build/moonsuite10.bin"
(cd "$ROOT/build" && sha256sum moonsuite10.fwsc > moonsuite10.fwsc.sha256)
echo "Done: $ROOT/build/moonsuite10.fwsc"
