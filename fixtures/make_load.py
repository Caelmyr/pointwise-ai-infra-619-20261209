#!/usr/bin/env python3
"""Generate two deterministic scratch-planning replays."""

from pathlib import Path
from random import Random
import sys


def groups():
    rng = Random(465392)
    for capacity, loops in ((524288, 1200), (393216, 900)):
        prefix = capacity - 192
        commands = [f'new 0 {prefix} 1', f'view 1 0 {prefix - 7} 7']
        for i in range(loops):
            width = rng.randrange(10, 45)
            align = 1 << rng.randrange(5)
            commands.extend((f'new 2 {width} {align}', f'new 3 70 {align}', 'view 4 2 1 3',
                             'new 5 24 32', 'use 4', 'end 4', 'end 2', 'end 3', 'end 5'))
        commands.extend(('use 1', 'end 1', 'end 0', f'new 0 {capacity} 1', 'end 0'))
        yield 94, capacity, commands


def generate(path):
    with path.open('w', encoding='ascii') as out:
        print('batches 2',file=out)
        for ident, capacity, commands in groups():
            print('plan', ident, capacity, len(commands), file=out)
            out.write('\n'.join(commands)+'\n')


if __name__ == '__main__':
    generate(Path(sys.argv[1]) if len(sys.argv) == 2 else Path(__file__).with_name('load.plan'))
