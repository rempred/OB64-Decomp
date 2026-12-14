#!/usr/bin/env python3
"""Independent MIPS disassembler and assembler worker for OB64 objdiff objects.

Reads a JSON manifest produced by tools/generate_objdiff.js, disassembles retail
US Rev 0 baserom slices into MIPS assembly using spimdisasm and per-scope symbol
tables, and assembles target/*.o files with the pinned GNU MIPS assembler. For
fast full-ROM generation, also assembles/copies verified raw compiler outputs
into base/*.o when requested by the manifest.
"""

import concurrent.futures
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import rabbitizer
import spimdisasm

_ROM = None
_AS_BIN = None
_AS_FLAGS = None
_OBJCOPY_BIN = None
_OUT_ROOT = None

_BRANCH_OP_RE = re.compile(
    r"^\s*(?:b|beq|bne|beqz|bnez|beql|bnel|blez|bgtz|bltz|bgez|"
    r"bltzal|bgezal|blezl|bgtzl|bltzl|bgezl|bc1t|bc1f|bc1tl|bc1fl)\b"
)
_ANON_RODATA_RE = re.compile(r"^(?:jtbl_|RO_(?:DBL_|FLT_|STR_)?|D_)[0-9A-Fa-f]{8}$")


def _init_worker(rom_path, as_bin, as_flags, objcopy_bin, out_root):
    global _ROM, _AS_BIN, _AS_FLAGS, _OBJCOPY_BIN, _OUT_ROOT
    _ROM = Path(rom_path).read_bytes()
    _AS_BIN = as_bin
    _AS_FLAGS = list(as_flags)
    _OBJCOPY_BIN = objcopy_bin
    _OUT_ROOT = Path(out_root)

    # Emit exact retail opcodes (avoid move -> addu/or mismatches) and numeric
    # COP0/FCR register operands accepted by GNU binutils 2.6.
    rabbitizer.config.pseudos_enablePseudos = False
    rabbitizer.config.regNames_vr4300Cop0NamedRegisters = False
    rabbitizer.config.regNames_userFpcCsr = False

    spimdisasm.common.GlobalConfig.ASM_COMMENT = False
    spimdisasm.common.GlobalConfig.GLABEL_ASM_COUNT = False
    spimdisasm.common.GlobalConfig.ASM_TEXT_LABEL = "glabel"
    spimdisasm.common.GlobalConfig.ASM_TEXT_END_LABEL = "endlabel"
    spimdisasm.common.GlobalConfig.ASM_DATA_LABEL = "dlabel"
    spimdisasm.common.GlobalConfig.ASM_DATA_END_LABEL = "enddlabel"
    spimdisasm.common.GlobalConfig.ASM_NM_LABEL = ""
    spimdisasm.common.GlobalConfig.ASM_USE_SYMBOL_LABEL = True
    spimdisasm.common.GlobalConfig.ASM_TEXT_FUNC_AS_LABEL = False
    spimdisasm.common.GlobalConfig.PRODUCE_SYMBOLS_PLUS_OFFSET = True
    spimdisasm.common.GlobalConfig.ALLOW_ALL_ADDENDS_ON_DATA = False


def _expand_labels(asm_text):
    out = []
    for line in asm_text.splitlines():
        m = re.match(r"^\s*glabel\s+(\S+)", line)
        if m:
            name = m.group(1)
            out.append(f".globl {name}")
            out.append(f".ent {name}")
            out.append(f".type {name}, @function")
            out.append(f"{name}:")
            continue
        m = re.match(r"^\s*endlabel\s+(\S+)", line)
        if m:
            name = m.group(1)
            out.append(f".end {name}")
            out.append(f".size {name}, . - {name}")
            continue
        m = re.match(r"^\s*jlabel\s+(\S+)", line)
        if m:
            out.append(f"{m.group(1)}:")
            continue
        if re.match(r"^\s*(?:dlabel|enddlabel)\b", line):
            continue
        out.append(line)
    return "\n".join(out)


def _rewrite_external_branches(sym, asm_text, vram_start, vram_end):
    """Preserve exact raw words for cross-unit PC-relative branches in hand-written ASM.

    GNU binutils 2.6 cannot emit R_MIPS_PC16 relocations to undefined symbols.
    Compiler-generated C never branches PC-relatively outside its unit, so this
    only triggers on split libgcc/libultra hand-written assembly routines.
    """
    branches = [ins for ins in sym.instructions if ins.isBranch()]
    if not any(ins.getBranchVramGeneric() < vram_start or ins.getBranchVramGeneric() >= vram_end for ins in branches):
        return asm_text

    out = []
    br_idx = 0
    for line in asm_text.splitlines():
        if _BRANCH_OP_RE.match(line) and br_idx < len(branches):
            ins = branches[br_idx]
            br_idx += 1
            dest = ins.getBranchVramGeneric()
            if dest < vram_start or dest >= vram_end:
                out.append(f"    .word 0x{ins.getRaw():08X}")
                continue
        out.append(line)
    return "\n".join(out)


def _has_writable_unallocated_rodata(elf_path):
    data = elf_path.read_bytes()
    if len(data) < 52 or data[:4] != b"\x7fELF":
        return False
    e_shoff = struct.unpack_from(">I", data, 32)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from(">HHH", data, 46)
    if not e_shoff or e_shstrndx >= e_shnum:
        return False
    str_off = e_shoff + e_shstrndx * e_shentsize
    shstr_offset, shstr_size = struct.unpack_from(">II", data, str_off + 16)
    shstr = data[shstr_offset:shstr_offset + shstr_size]
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        sh_name, _sh_type, sh_flags, _sh_addr, _sh_off, sh_size = struct.unpack_from(">IIIIII", data, off)
        if sh_size > 0 and sh_flags == 1:
            end = shstr.find(b"\x00", sh_name)
            sec_name = shstr[sh_name:end if end != -1 else None]
            if sec_name == b".rodata":
                return True
    return False


def _build_one(unit):
    name = unit["name"]
    try:
        profile = unit.get("profile", "kmc-o2")
        is_ido = profile.startswith("ido-")
        spimdisasm.common.GlobalConfig.COMPILER = (
            spimdisasm.common.Compiler.IDO if is_ido else spimdisasm.common.Compiler.KMC
        )
        spimdisasm.common.GlobalConfig.DETECT_REDUNDANT_FUNCTION_END = is_ido

        ctx = spimdisasm.common.Context()
        ctx.changeGlobalSegmentRanges(0, len(_ROM), 0x80000000, 0x80800000)
        # Never turn non-KSEG0 integers (e.g. 0x7FFFFFFF), MIPS R4300i hardware
        # exception vectors (0x80000000..0x800002FF), or N64 KSEG1 hardware MMIO
        # registers (0xA0000000..0xBFFFFFFF) into fake relocations.
        ctx.addBannedSymbolRange(0x00000000, 0x80000300)
        ctx.addBannedSymbolRange(0xA0000000, 0xC0000000)
        ctx.globalSegment.readSplatSymbolAddrs(Path(unit["symFile"]))

        text_rom_start = unit["textRomStart"]
        text_rom_end = unit["textRomEnd"]
        text_vram_start = unit["textVramStart"]
        text_vram_end = text_vram_start + (text_rom_end - text_rom_start)

        text_sec = spimdisasm.mips.sections.SectionText(
            ctx, text_rom_start, text_rom_end, text_vram_start, name, _ROM, 0, None
        )
        ro_secs = []
        for idx, rs in enumerate(unit.get("rodataSlices", [])):
            ro = spimdisasm.mips.sections.SectionRodata(
                ctx, rs["romStart"], rs["romEnd"], rs["vram"], f"{name}_ro{idx}", _ROM, 0, None
            )
            ro_secs.append((rs, ro))
        data_secs = []
        for idx, ds in enumerate(unit.get("dataSlices", [])):
            da = spimdisasm.mips.sections.SectionData(
                ctx, ds["romStart"], ds["romEnd"], ds["vram"], f"{name}_da{idx}", _ROM, 0, None
            )
            data_secs.append((ds, da))

        text_sec.analyze()
        for _, ro in ro_secs:
            ro.analyze()
        for _, da in data_secs:
            da.analyze()

        parts = [".set noat", ".set noreorder", ".section .text"]
        for sym in text_sec.symbolList:
            expanded = _expand_labels(sym.disassemble())
            parts.append(_rewrite_external_branches(sym, expanded, text_vram_start, text_vram_end))

        aux_local_names = []
        emitted_ro_labels = set()
        if ro_secs:
            parts.append(".section .rodata")
            for rs, ro in ro_secs:
                slice_len = rs["romEnd"] - rs["romStart"]
                use_align8 = (rs["vram"] & 7) == 0 and (rs.get("kind") == "aux" or slice_len % 8 == 0)
                parts.append(".balign 8" if use_align8 else ".balign 4")
                for sym in ro.symbolList:
                    sym_name = sym.getName()
                    if rs.get("kind") == "aux" and _ANON_RODATA_RE.match(sym_name):
                        if sym_name not in emitted_ro_labels:
                            emitted_ro_labels.add(sym_name)
                            aux_local_names.append(sym_name)
                            parts.append(f".L{sym_name}:")
                        parts.append(_expand_labels(sym.disassemble()))
                    else:
                        if sym_name not in emitted_ro_labels:
                            emitted_ro_labels.add(sym_name)
                            parts.append(f".type {sym_name}, @object")
                            parts.append(f"{sym_name}:")
                        parts.append(_expand_labels(sym.disassemble()))
                        parts.append(f".size {sym_name}, . - {sym_name}")

        if data_secs:
            parts.append(".section .data")
            for _, da in data_secs:
                parts.append(".balign 4")
                for sym in da.symbolList:
                    sym_name = sym.getName()
                    parts.append(f".type {sym_name}, @object")
                    parts.append(f"{sym_name}:")
                    parts.append(_expand_labels(sym.disassemble()))
                    parts.append(f".size {sym_name}, . - {sym_name}")

        asm_str = "\n".join(parts) + "\n"
        for sym_name in set(aux_local_names):
            asm_str = re.sub(rf"\b{re.escape(sym_name)}\b", f".L{sym_name}", asm_str)

        target_o = Path(unit["targetObj"])
        target_s = target_o.with_suffix(".s")
        target_o.parent.mkdir(parents=True, exist_ok=True)
        target_s.write_text(asm_str, encoding="utf-8")

        res1 = subprocess.run(
            [_AS_BIN, *_AS_FLAGS, "-o", str(target_o), str(target_s)],
            capture_output=True,
            text=True,
        )
        if res1.returncode != 0:
            return (name, False, f"target assemble failed: {res1.stderr.strip()[:400]}")

        base_mode = unit.get("baseMode", "none")
        if base_mode == "copy-raw":
            base_o = Path(unit["baseObj"])
            base_o.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(unit["rawCompilerObject"], base_o)
        elif base_mode == "assemble-compiler-s":
            base_o = Path(unit["baseObj"])
            base_o.parent.mkdir(parents=True, exist_ok=True)
            res2 = subprocess.run(
                [_AS_BIN, *_AS_FLAGS, "-o", str(base_o), unit["compilerAssembly"]],
                capture_output=True,
                text=True,
            )
            if res2.returncode != 0:
                return (name, False, f"base assemble failed: {res2.stderr.strip()[:400]}")
            if _OBJCOPY_BIN and _has_writable_unallocated_rodata(base_o):
                fixed_o = base_o.with_suffix(".fixed.o")
                res3 = subprocess.run(
                    [_OBJCOPY_BIN, "--set-section-flags", ".rodata=alloc,readonly,load,data", str(base_o), str(fixed_o)],
                    capture_output=True,
                    text=True,
                )
                if res3.returncode != 0:
                    return (name, False, f"rodata flag fix failed: {res3.stderr.strip()[:400]}")
                fixed_o.replace(base_o)

        return (name, True, None)
    except Exception as exc:
        return (name, False, f"exception: {exc}")


def main():
    if len(sys.argv) != 2:
        sys.stderr.write("Usage: objdiff_disasm.py <manifest.json>\n")
        return 2
    manifest = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
    units = manifest["units"]
    workers = int(manifest.get("workers") or min(16, os.cpu_count() or 4))
    workers = max(1, min(workers, len(units) or 1))

    errors = []
    ok = 0
    if workers == 1 or len(units) <= 2:
        _init_worker(manifest["romPath"], manifest["asBin"], manifest["asFlags"], manifest.get("objcopyBin"), manifest["outRoot"])
        for u in units:
            name, success, err = _build_one(u)
            if success:
                ok += 1
            else:
                errors.append((name, err))
    else:
        chunksize = max(1, min(8, len(units) // (workers * 2) or 1))
        with concurrent.futures.ProcessPoolExecutor(
            max_workers=workers,
            initializer=_init_worker,
            initargs=(manifest["romPath"], manifest["asBin"], manifest["asFlags"], manifest.get("objcopyBin"), manifest["outRoot"]),
        ) as ex:
            for name, success, err in ex.map(_build_one, units, chunksize=chunksize):
                if success:
                    ok += 1
                else:
                    errors.append((name, err))

    if errors:
        sys.stderr.write(f"objdiff_disasm failed on {len(errors)}/{len(units)} units:\n")
        for name, err in errors[:20]:
            sys.stderr.write(f"  {name}: {err}\n")
        return 1

    print(json.dumps({"status": "ok", "built": ok, "total": len(units)}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
