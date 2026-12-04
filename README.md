# Custom BPF Interpreter/JIT Compiler

## Versions To Benchmark

1. naive switch interpreter - the baseline
2. threaded dispatch (computed goto): lowers dispatch overhead and improves branch prediction
3. pre-decoded instructions: decode once into an internal format and skip re-parsing
4. baseline JIT (template-based, eBPF registers kept in memory)
5. JIT with register mapping (eBPF registers in ARM64 registers) - removes memory traffic
6. peephole JIT optimizations (immediates, fewer redundant ops, better branch layout)
7. stretch: verifier-enabled optimization (removing checks proven safe)

## Building eBPF programs

Programs must be written in restricted C - clang compiles them to eBPF bytecode.

Restricted:
- No libc (printf, malloc, memcpy, etc.)
- Stack limit of 512B
- Bounded loops
- Input comes in ctx: pointer to a buffer

example: programs/sum.c
```c
__attribute__((section("prog")))
uint64_t sum(uint8_t *ctx) {
    uint64_t total = 0;
    for (int i = 0; i < 64; i++)  
        total += ctx[i];
   return total;
}
```

**Build with**: 
```
clang -O2 -target bpf -c sum.c -o sum.o // compile with -02 for better performance
```

**Check build**:
```
file sum.o
```
You should see: sum.o: ELF 64-bit LSB relocatable, eBPF, version 1 (SYSV)...
- 64B and little endian (can be directly memcpy'd for Macs)

**Look at bytecode**:
```
/opt/homebrew/opt/llvm/bin/llvm-objdump -d sum.o
```

**Check BPF instructions**"
```
/opt/homebrew/opt/llvm/bin/llvm-objdump -d sum.o

sum.o:  file format elf64-bpf

Disassembly of section prog:

0000000000000000 <sum>:
       0:       b7 00 00 00 00 00 00 00 r0 = 0x0
       1:       b7 02 00 00 00 00 00 00 r2 = 0x0
<L0>:
       2:       bf 13 00 00 00 00 00 00 r3 = r1
       3:       0f 23 00 00 00 00 00 00 r3 += r2
       4:       71 33 00 00 00 00 00 00 w3 = *(u8 *)(r3 + 0x0)
       5:       0f 30 00 00 00 00 00 00 r0 += r3
       6:       07 02 00 00 01 00 00 00 r2 += 0x1
       7:       15 02 01 00 40 00 00 00 if r2 == 0x40 goto +0x1 <L1>
       8:       05 00 f9 ff 00 00 00 00 goto -0x7 <L0>
<L1>:
       9:       95 00 00 00 00 00 00 00 exit
```

More examples can be taken from: 
- https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/samples/bpf
- https://github.com/vbpf/ebpf-samples


## Why ARM?

ARM64 is now the dominant architecture for client devices (Apple Silicon Macs, iPhones, Android) and is growing quickly in the cloud (AWS Graviton, Ampere). eBPF is increasingly deployed on ARM64 systems, and the Linux kernel ships its own arm64 eBPF JIT, providing a real-world reference point. ARM64's fixed-width encoding and large register file also make it well suited to a register-mapped JIT, as all eBPF registers fit directly in hardware registers, which isolates the effect of eliminating memory traffic. Finally, targeting ARM64 lets me develop, test, and profile natively on Apple Silicon using hardware performance counters, with no emulation as a Mac devotee.


## References Used during this implementation

Big guy: https://github.com/qmonnet/awesome-ebpf

### BPF ISA and Implementation 
- **https://docs.cilium.io/en/stable/reference-guides/bpf/architecture/**
- https://docs.kernel.org/bpf/standardization/instruction-set.html
- https://pdos.csail.mit.edu/6.1810/2026/readings/bpf-usenix93.pdf
- https://pdos.csail.mit.edu/6.1810/2026/lec/bpf/engine/
- https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/samples/bpf/bpf_insn.h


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
- https://6112-fa26.github.io/6112-fa26-website/lectures/


### JIT 
- https://www.scribd.com/document/649399058/demystify-ebpf-jit-compiler
- https://dev.to/syed_anzar/how-ebpf-actually-runs-inside-the-linux-kernel-the-verifier-jit-and-bpf-maps-4oa0

### ARM
- https://armasm.com/docs/registers-and-memory/register-overview/
- My computer: https://www.notebookcheck.net/Apple-M4-10-cores-Processor-Benchmarks-and-Specs.835975.0.html
