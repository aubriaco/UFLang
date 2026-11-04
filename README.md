# UFL and UFI

UFL (Ubriaco’s Functional Language) is a small scripting language created by
Alessandro Ubriaco. UFI is its C++ interpreter. The original project was
published on [SourceForge](https://sourceforge.net/projects/uflang/) under GPLv2.

```ufl
def count 3;
while count > 0;
    print count;
    print "\n";
    def count {count + -1};
end;
```

Statements end with a semicolon. See `bin/build` for examples of arithmetic,
arrays, loops, functions, console input, and native extensions.

## Build and run

Use CMake 3.16 or later and a C++17 compiler. No third-party packages are needed.

### Windows

From a terminal with the Visual Studio C++ tools installed:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\bin\Release\ufi.exe .\bin\build\hello_world.ufl
.\build\bin\Release\ufi.exe .\bin\build\writefile.ufl
```

The Windows build places the file I/O, networking, and Win32 extensions in the
`lib` directory next to UFI. Each extension consists of a DLL with the
`.uflib` suffix and a `.ufdir` list of exported functions. Use the extension
binaries from the same build as the interpreter.

### Linux

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/bin/Release/ufi bin/build/hello_world.ufl
```

Linux supports the core language. Scripts that use `@lib:` require the
Windows build. Scripts that end in `pause;` wait for Enter or end of input.

Array indices are zero-based. An out-of-range read or assignment reports an
error and exits with a nonzero status.

The original Visual C++ 2005 projects, 32-bit binaries, and source for the
registry helper and HTTP updater remain in the archive for historical
reference. The CMake build produces UFI and its supported extensions.
