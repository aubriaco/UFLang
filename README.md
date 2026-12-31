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

Statements end with a semicolon. See `examples/` for runnable examples.

## Build and run

Use CMake 3.16 or later and a C++17 compiler. No third-party packages are needed.

### Windows

From a terminal with the Visual Studio C++ tools installed:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\bin\Release\ufi.exe .\examples\hello_world.ufl
.\build\bin\Release\ufi.exe .\examples\writefile.ufl
```

The Windows build places the file I/O, networking, and Win32 extensions in the
`lib` directory next to UFI. Each extension consists of a DLL with the
`.uflib` suffix and a `.ufdir` list of exported functions. Use the extension
binaries from the same build as the interpreter.

### Linux

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/bin/Release/ufi examples/hello_world.ufl
./build/bin/Release/ufi examples/writefile.ufl
(cd build && ctest --output-on-failure)
```

Linux supports the core language and the native file I/O extension. The
build creates `build/bin/Release/lib/fileio.uflib` (an ELF shared object) and
`fileio.ufdir` (the exported-function directory). Both must be present in
the `lib` directory next to the matching interpreter executable. UFI uses
`dlopen` and `dlsym` on Linux, resolving the extension directory relative
to the actual executable, not the current working directory. Windows
continues to use DLLs with the same `.uflib` filename convention.

The networking and Win32 extensions remain Windows-only. Scripts that end
in `pause;` wait for Enter or end of input.

### File I/O extension

```ufl
@lib:fileio;

def fp (file_open "example.txt" "wb");
if fp != 0;
    file_writeStr fp "Hello from UFL!\n";
    file_close fp;
end;

def fp (file_open "example.txt" "rb");
if fp != 0;
    def size (file_size fp);
    print (file_readStr fp size);
    file_close fp;
end;
```

| Function | Return value / behavior |
| --- | --- |
| `file_open path mode` | Positive integer handle, or 0 if the file cannot be opened. |
| `file_close handle` | Closes the file; no return value. |
| `file_readStr handle size` | Reads up to size bytes, or an empty string at EOF. |
| `file_writeStr handle text` | Writes the string's bytes; no return value. |
| `file_size handle` | File size in bytes; preserves the current position. |
| `file_readNTStr handle` | String up to the first NUL byte or EOF. |
| `file_readInt handle` | Reads a native C++ int. |
| `file_readFloat handle` | Reads a native C++ float. |

File paths are relative to the process's current working directory. The
mode uses standard C fopen modes (e.g. r, w, a, rb, wb, ab, r+).
Use binary modes when working with byte-exact files.

Handles are opaque positive UFL integers, not memory addresses. Invalid or
closed handles, type errors, failed I/O, incomplete numeric reads, and file
sizes beyond the UFL signed-int range produce an interpreter error rather
than allowing an invalid pointer dereference or silent truncation. Never
use a handle after closing it. Numeric binary reads use the platform's native
representation and byte order; they do not perform endian conversion.
Fixed-length string reads can preserve NUL bytes for writing back to a
file, although UFL's print displays only up to the first NUL.

Rebuild the interpreter and extension together; the native C++ ABI is not
guaranteed to match earlier UFI binaries or other compiler configurations.
The same `@lib:fileio;` script syntax and all eight original function names
are retained.

Array indices are zero-based. An out-of-range read or assignment reports an
error and exits with a nonzero status.

The original Visual C++ 2005 project files and source for the registry helper
and HTTP updater remain in the archive for historical reference. Use the
modern CMake/C++17 build for UFI and its supported extensions.
