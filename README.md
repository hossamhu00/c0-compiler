# C0 Compiler

A small educational compiler for a C0-style language, implemented in C++. It reads a source file, tokenizes and parses it, builds three-address intermediate code, and translates that code to MIPS assembly.

## Project layout

| Path | Contents |
| --- | --- |
| `C0 Compiler Source code/` | C++ source, Code::Blocks project, prebuilt Windows executable, and MARS simulator JAR |
| `c0 language grammar.txt` | Language grammar notes |
| `Data tables and figures/` | Diagrams and tables documenting the language and compiler |
| `C0 compiler - 2019380132 - Albasleh Alesar.pdf` | Compiler project report |
| `Tests -ALBASLEH ALESAR 2019380132.pdf` | Test/documentation PDF |
| `Source/Translation instructions source.pdf` | MIPS translation reference material |

## Compiler pipeline

1. **Lexing** — `Lexer.cpp` converts source text into tokens defined in `Token.h` and `global.h`.
2. **Parsing and semantic checks** — `Parser.cpp` parses declarations, functions, statements and expressions, maintains symbol tables, and reports errors through `ErrorHandler.cpp`.
3. **Intermediate code** — `MiddleCode.cpp` stores three-address instructions such as arithmetic, branches, calls, array operations, reads, and writes.
4. **MIPS translation** — `MIPSTranslator.cpp` translates the intermediate instructions into assembly.

On a successful compile, `main.cpp` writes these files in the **current working directory**:

- `LexerResult.txt` — token listing
- `MiddleCode.txt` — three-address code
- `MIPS.asm` — generated MIPS assembly

On errors, the program prints diagnostics to the console and does not emit successful build output.

## Building and running

The included project file is `C0 Compiler Source code/Compiler.cbp`, configured for GCC in Code::Blocks. Open it in Code::Blocks and build the Debug or Release target.

A prebuilt Windows executable is also included at `C0 Compiler Source code/bin/Debug/Compiler.exe`. Run it from the directory where you want the output files, enter the path to a C0 source file when prompted, and press Enter. For example, if the executable is launched from the source-code directory and the input is `sample.c0` in that directory, enter:

```text
sample.c0
```

The project includes `Mars4_5.jar` for running generated MIPS assembly with the MARS simulator. Open `MIPS.asm` in MARS after compilation.

## Language coverage

The grammar notes describe integer and character constants and variables, arrays, functions, `if`/`else`, loops, `switch`, `scanf`, `printf`, and `return`. The implementation’s parser has explicit support for `for` loops and `switch`/`case`/`default`; use the parser source as the definitive reference for implemented syntax.

The grammar file is a set of informal notes and has some encoding damage. It also does not fully match the implementation (for example, the parser implements `for`, while the notes describe a `do ... while` form). Treat it as a language overview rather than a guaranteed formal specification.

## Implementation notes

- The executable is interactive: it asks for one source-file path on standard input.
- Output paths are relative to the process working directory, not the input file’s directory.
- The repository contains build outputs (`.o` files and `Compiler.exe`) alongside source code.
- No standalone automated test runner or sample `.c0` input files are included in the project tree.
