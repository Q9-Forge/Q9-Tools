# iso2kr

`iso2kr` converts some ISO C function definitions to traditional K&R
definitions. It is based on the historical `ansi2knr` program.

## Build

From this directory, use the SDK's `qmake` tool:

```sh
qmake all
```

The host builds are written to the selected SDK's `macOS/.../CMDS` directories.

## Usage

```sh
iso2kr input.c output.c
```

With no output filename, the converted source is written to standard output:

```sh
iso2kr input.c
```

The input file is not changed when a separate output file is supplied.

## Limitations

- This is a heuristic converter for function definitions. It does not convert
  function prototypes in headers.
- It recognizes common definitions with the function name at the start of a
  line, including `int name(...) {` and definitions with `{` on the next line.
- It does not translate other newer C syntax, such as `//` comments or C99
  language features. Review and compile converted code with the intended
  target compiler.
- The source includes its original license text. Keep it with the source when
  redistributing the converter.
