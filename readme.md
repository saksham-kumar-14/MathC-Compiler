# TODO
- [x] Lexing
- [x] parsing
- [x] IC gen
- [x] Basic blocks
- [x] Quad interpreter
- [x] Tests
- [ ] Local optimisations
- [ ] Global optimisations
- [ ] loops and SSA
- [x] LLVM IR backend 
- [ ] native backend / own codegen
- [ ] and more ...

# Usage
```sh
make all                          # build ./a.out (needs bison, flex)
./a.out input.txt                 # quads
./a.out -cfg input.txt            # CFG (dot)
./a.out -run input.txt            # interpret
./a.out -llvm input.txt > out.ll  # LLVM IR
clang -O2 out.ll rt.c -o prog     # or: make native
```
Arrays are capped at `ARRAY_CAP` elements in the LLVM backend (`llvm.c`).

# Other architectures
```sh
clang -O2 --target=x86_64-unknown-linux-gnu -S out.ll -o out.s   # asm for any target
clang -O2 --target=x86_64-apple-darwin out.ll rt.c -o prog_x86   # executable
```

# Tests
```sh
make test                  # interpreter + LLVM (-O0, -O2) vs tests/*.expected
sh tests/run_tests.sh -u   # regenerate .expected from the interpreter
```
Add a test: write `tests/foo.txt`, run `-u`, check `tests/foo.expected`. Name error cases `err_*.txt`.
