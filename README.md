# Custom BPF Interpreter/JIT Compiler

## Versions Benchmarked

1. v0, naive switch interpreter: the baseline.
2. v1, threaded dispatch (computed goto): lowers dispatch overhead and improves branch prediction.

3. v2, pre-decoded instructions: decode once into an internal format and skip re-parsing, which cuts decode work.

4. v3, baseline JIT (template-based, eBPF registers kept in memory): removes dispatch entirely.

5. v4, JIT with register mapping (eBPF registers in ARM64 registers): removes memory traffic. That's your stack-caching lesson, applied.

6. v5, peephole JIT optimizations (immediates, fewer redundant ops, better branch layout): improves code quality.

7. v6, stretch: verifier-enabled optimization (removing checks proven safe): shows analysis turning into speed.

## Why ARM?

ARM64 is now the dominant architecture for client devices (Apple Silicon Macs, iPhones, Android) and is growing quickly in the cloud (AWS Graviton, Ampere). eBPF is increasingly deployed on ARM64 systems, and the Linux kernel ships its own arm64 eBPF JIT, providing a real-world reference point. ARM64's fixed-width encoding and large register file also make it well suited to a register-mapped JIT, as all eBPF registers fit directly in hardware registers, which isolates the effect of eliminating memory traffic. Finally, targeting ARM64 lets me develop, test, and profile natively on Apple Silicon using hardware performance counters, with no emulation as a Mac devotee.

## References Used during this implementation

### BPF ISA and Implementation 
- https://docs.kernel.org/bpf/standardization/instruction-set.html
- https://pdos.csail.mit.edu/6.1810/2026/readings/bpf-usenix93.pdf
- https://pdos.csail.mit.edu/6.1810/2026/lec/bpf/engine/


### BPF Usage and Program Types
- https://docs.ebpf.io/linux/program-type/
- https://lwn.net/Articles/740157/
- https://ebpf.io/what-is-ebpf
- https://docs.upwind.io/public/introduction/concepts/ebpf/ebpf-vs-kernel
- https://www.sysdig.com/blog/the-art-of-writing-ebpf-programs-a-primer

### Optimizations
- https://agner.org/optimize/
- https://godbolt.org/
- https://www.complang.tuwien.ac.at/forth/threaded-code.html


### JIT 
- https://www.scribd.com/document/649399058/demystify-ebpf-jit-compiler
- https://dev.to/syed_anzar/how-ebpf-actually-runs-inside-the-linux-kernel-the-verifier-jit-and-bpf-maps-4oa0