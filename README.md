# pl

Small C building blocks for embedded and host code, free of any platform: no
HAL, no registers, no operating-system calls. Each module does one job,
depends only on the C standard library, and is a build target of its own, so
a project takes only the modules it uses.

## Modules

None yet. Planned: `byteorder`, `crc`, `ringbuf`, `cobs`.

## What belongs here

A module joins `pl` when it has no platform code, does one job, has a project
that uses it, and stands alone. Drivers, serial ports, timers and logging
belong elsewhere.

## Licence

MIT (`LICENSE`).

Parts of this repository are written with Claude Code, under the author's
direction and review.
