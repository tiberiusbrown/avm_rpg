"""Compile-only diagnostics: a map with more than six chunks with handlers in a block of three by
three chunks must fail to build, and so must a larger limit."""
from pathlib import Path
import subprocess
import sys

compiler, source, build = sys.argv[1:]
root = Path(source)
work = Path(build) / 'chunk-limit-validation'
work.mkdir(exist_ok=True)


def compile_map(name, occupied, include=root / 'src'):
    # A map of four by three chunks, with handlers in the first `occupied` chunks of its first block.
    path = work / (name + '.cpp')
    path.write_text(f'''#include "chunk_limit.h"
constexpr CrowdedBlock block = crowded_block(4, 3, [](unsigned column, unsigned row) {{
    return column < 3 && row * 3 + column < {occupied};
}});
static_assert(WithinChunkLimit<1, 0, block.column, block.row, block.count>::value);
''')
    if Path(compiler).stem.lower() in ('cl', 'clang-cl'):
        command = [compiler, '/nologo', '/std:c++20', '/Zs', '/I' + str(include), str(path)]
    else:
        command = [compiler, '-std=c++20', '-fsyntax-only', '-I' + str(include), str(path)]
    return subprocess.run(command, text=True, capture_output=True)


result = compile_map('six', 6)
assert not result.returncode, result.stdout + result.stderr

result = compile_map('seven', 7)
diagnostics = result.stdout + result.stderr
assert result.returncode and 'never raise the limit' in diagnostics, diagnostics
assert '1, 0, 0, 0, 7' in diagnostics, ('the error names the block', diagnostics)

# Raising the limit to make a map fit fails as well.
raised = work / 'raised'
raised.mkdir(exist_ok=True)
header = (root / 'src' / 'chunk_limit.h').read_text()
assert header.count('CHUNK_PLAN_CAPACITY = 6;') == 1
(raised / 'chunk_limit.h').write_text(header.replace('CHUNK_PLAN_CAPACITY = 6;',
                                                     'CHUNK_PLAN_CAPACITY = 9;'))
result = compile_map('raised_limit', 7, raised)
diagnostics = result.stdout + result.stderr
assert result.returncode and 'the chunk limit is six' in diagnostics, diagnostics
