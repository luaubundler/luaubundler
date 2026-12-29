# Luaubundler | v0.0.1a-cpp

**A Luau bundler written in C++20.**

Luaubundler recursively discovers and bundles Luau modules into a single output file. It features a custom macro system, debug guards, formatting, minification and a graphical user interface.

This is the first public alpha release of the C++ rewrite of Luaubundler.

If you encounter any bugs, have suggestions, or need support, join the [Discord server](https://discord.gg/2aNwJ66MVE).

---

## Features

- **Recursive Module Discovery** – Automatically discovers and processes required modules, including nested dependencies.
- **Custom Macro System** – Provides macros for file operations, JSON loading, metadata, directory listing and more.
- **Debug Guards** – Include or exclude sections of code and their dependencies depending on the selected debug configuration.
- **Formatting** – Format generated Luau output with configurable formatting options.
- **Minification** – Minify generated output and optionally rename local variables.
- **Graphical User Interface** – A native Windows GUI built using Dear ImGui, Win32 and Direct3D 11.
- **Build Information** – Generated output includes build metadata such as the bundler version, build date, execution time and optimisation mode.

## Macros

Luaubundler includes a custom macro system that provides additional functionality during bundling.

For detailed macro documentation, usage examples and explanations, visit the [Luaubundler GitBook](https://luaubundler.gitbook.io/luaubundler-docs/).

**Note:** The GitBook currently documents the original Lua implementation. Some information may differ from the C++ rewrite (`v0.0.1a-cpp`).

---

## Requirements

- Windows
- Windows SDK
- Microsoft Visual C++ Runtime

For building from source:

- Visual Studio 2022 or newer with C++ development tools.
- CMake 3.20 or newer.
- C++20-compatible compiler.

## Building from Source

Clone the repository:

```bash
git clone https://github.com/swiftdev/luaubundler-cpp.git
cd luaubundler
```

Configure the project:

```bash
cmake -B build -S .
```

Build the Release configuration:

```bash
cmake --build build --config Release
```

The executable will be generated in the corresponding build configuration output directory.

---

## Changelog

### Added

```text
[+] - Rewritten Luaubundler in C++20.
[+] - Added a native graphical user interface using Dear ImGui.
[+] - Added Win32 and Direct3D 11 rendering.
[+] - Added recursive Luau module discovery and bundling.
[+] - Added AST-based require() detection using the official Luau parser.
[+] - Added a custom macro processing system.
[+] - Added LBN_READ_FILE.
[+] - Added LBN_LOAD_JSON.
[+] - Added LBN_LSDIR.
[+] - Added LBN_IMPORT_ALL.
[+] - Added LBN_METADATA.
[+] - Added build information macros.
[+] - Added debug guards.
[+] - Added conditional dependency handling for debug guards.
[+] - Added formatting and minification through Tempr.
[+] - Added configurable build options.
[+] - Added build statistics and execution time reporting.
[+] - Added build logging and status reporting.
```

### Changed

```text
[*] - Replaced the original Lua implementation with a C++20 implementation.
[*] - Reworked module discovery and dependency resolution.
[*] - Reworked macro processing and source replacements.
[*] - Reworked JSON loading and conversion into Luau tables.
[*] - Reworked the build pipeline.
[*] - Replaced the previous command-line-oriented workflow with a graphical interface.
[*] - Integrated Tempr for formatting and minification.
```

### Fixed

```text
[=] - Improved handling of nested module dependencies.
[=] - Fixed module caching and nil return handling.
[=] - Fixed debug-guard dependency handling.
[=] - Fixed string escaping in generated macro replacements.
[=] - Fixed JSON conversion for nested objects and arrays.
[=] - Fixed dependency discovery when processing metadata.
[=] - Improved handling of invalid files and unresolved dependencies.
```

---

## Credits

Luaubundler uses the following third-party projects:

- [Luau](https://github.com/luau-lang/luau) – Luau parser and compiler infrastructure.
- [Dear ImGui](https://github.com/ocornut/imgui) – Graphical user interface.
- [nlohmann/json](https://github.com/nlohmann/json) – JSON parsing.
- [Tempr](https://github.com/swiftdev/Tempr) – Luau formatting and minification.

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for third-party licensing information.

---

## Contact

Discord: **@swi.ft**

Support: https://discord.gg/2aNwJ66MVE

GitHub: https://github.com/swiftdev

---

## License

Luaubundler is distributed under the **Luaubundler Custom Source-Available Licence**.

You are permitted to use, modify and redistribute the software free of charge, provided that you comply with the licence terms and provide appropriate attribution.

Commercial exploitation or sale of Luaubundler itself, including modified versions, is prohibited without prior written permission.

**Commercial use and distribution of output generated using Luaubundler is explicitly permitted.**

See the [LICENSE](LICENSE) file for the complete terms.