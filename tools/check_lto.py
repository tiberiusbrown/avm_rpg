"""Verify singleton state and compile-time map positions in full-LTO IR."""

import json
from pathlib import Path
import re
import subprocess


def inspect_lto(compiler, elf):
    elf = Path(elf)
    bitcode = Path(str(elf) + ".0.4.opt.bc")
    ir_path = elf.with_suffix(".optimized.ll")
    # Serialize the bitcode that LTO already optimized.
    subprocess.run(
        [
            str(compiler), "-S", "-emit-llvm", "-Xclang", "-disable-llvm-passes",
            str(bitcode), "-o", str(ir_path),
        ],
        check=True,
    )
    ir = ir_path.read_text()
    lines = ir.splitlines()
    is_game = elf.stem != "m0_proof"
    signatures = []
    for line in lines:
        if not line.startswith("define"):
            continue
        match = re.match(r"define.*?@([^ (]+)\(", line)
        if not match:
            continue
        name = match[1]
        if not re.search(r"RK?4Game", name):
            continue
        start = match.end()
        end = start
        depth = 1
        while depth:
            assert end < len(line), "unterminated LLVM function signature"
            depth += (line[end] == "(") - (line[end] == ")")
            end += 1
        arguments = line[start : end - 1]
        assert not re.search(r"\bptr\b[^,]*%(?:g|game)(?:[., ]|$)", arguments), (
            f"Game argument survived LTO: {name}({arguments})"
        )
        signatures.append({"function": name, "optimized_arguments": arguments})

    dispatch_tables = []
    if is_game:
        global_lines = [line for line in lines if line.startswith("@")]
        # LTO may keep a numbered copy of the type name; every unit declares the same layout.
        game_definition = next(
            (line for line in global_lines if line.startswith("@game = ")), ""
        )
        assert re.match(r"@game = internal global %struct\.Game(?:\.\d+)? ", game_definition), (
            "expected one guest Game object"
        )
        assert not signatures, "Game-reference helpers should use the singleton directly"
        if elf.stem.startswith("rpg"):
            for service in ("save", "load"):
                calls = [line for line in lines if "call addrspace(1)" in line
                         and f"@llvm.avm.{service}(" in line]
                assert calls and all(re.search(r"\bptr\b[^,]*@game,", line) for line in calls), (
                    f"{service} must use the live Game buffer"
                )
        assert "@saved_record" not in ir, "duplicate save buffer survived LTO"

        # Value NTTPs must resolve to immediate coordinates, including template parameter objects.
        stored_positions = [
            line for line in global_lines
            if "%struct.TilePos" in line and re.search(r"(?:global|constant) %struct\.TilePos\b", line)
        ]
        assert not stored_positions, f"map tile position storage survived LTO: {stored_positions}"

        dispatch_tables = [
            line for line in global_lines
            if "functionsE =" in line and ("ChunkTable" in line or "Resolvers" in line)
        ]
        assert dispatch_tables, "expected ROM chunk/resolver tables"
        assert all("addrspace(1) constant" in line for line in dispatch_tables), (
            "dispatch tables must be immutable program-memory objects")
        assert 'p1:24:8' in ir, "code pointers must retain their 24-bit representation"
    result = {
        "game_reference_arguments_eliminated": True,
        "unconditional_global_game": is_game,
        "live_game_saved_without_buffer": elf.stem.startswith("rpg"),
        "retained_game_rule_functions": signatures,
        "map_tile_position_storage_eliminated": True,
        "rom_dispatch_tables": len(dispatch_tables),
        "code_pointer_bits": 24,
        "optimized_ir": ir_path.name,
    }
    Path(str(elf) + ".lto.json").write_text(json.dumps(result, indent=2) + "\n")
    return result
