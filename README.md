# exponentialcms-client-dos

The DOS client of the [Exponential](https://github.com/se7enxweb/exponential) content REST API
(`/api/content/v1`): a C library for 32-bit protected-mode DOS (DJGPP) that reads an Exponential installation over
HTTPS, with a command line example (`EXPCAT.EXE`) and a text-mode reader (`EXPREAD.EXE`, 80x25: arrow keys through a
location's children, Enter to read). TCP/IP comes from [Watt-32](https://github.com/gvanem/Watt-32) over a packet
driver, TLS 1.2 and 1.3 from [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 LTS.

It is generated from the kernel's headless contract: the OpenAPI 3.1 document every installation serves at
`/api/openapi.json` and the kernel keeps as `share/api/exponential-core.openapi.json` (copied to `schema/`, with
its source commit and schema hash in `schema/SOURCE.json`). `scripts/generate.py` writes the C layer,
`include/exponential/exp_api.h` and `src/exp_api.c`. The portable core (the JSON parser, the HTTP/1.1 client, the
generator) is the one of the [Amiga client](https://github.com/se7enxweb/exponentialcms-client-amiga), copied (see
[The shared core](#the-shared-core)); the TLS transport is shared with the legacy build of the
[Win32 client](https://github.com/se7enxweb/exponentialcms-client-win32).

## What you need

- A 386 or better with a 387 (or DJGPP's `EMU387.DXE` and `SET 387=N`); a 486 or better is recommended, and for
  `https://` a fast 486 or a Pentium: a TLS handshake takes seconds on a 486/33. `EXPCATP.EXE` and `EXPREADP.EXE`,
  built without TLS, read `http://` sites (a local network, a proxy that terminates TLS) on any 386.
- 4 MB of RAM or more; MS-DOS 5 or later, FreeDOS, or a DOS box with DPMI (Windows 9x, DOSBox-X).
- A DPMI host: under plain DOS, `CWSDPMI.EXE` (in the archive) beside the programs or on the `PATH`.
- A packet driver for the network card, loaded first: for an NE2000 (also the NE2000 of DOSBox-X and QEMU),
  `NE2000.COM` from the Crynwr collection: `NE2000 0x60 3 0x300`.
- `WATTCP.CFG`, Watt-32's settings: the archive has one for DHCP; `SET WATTCP.CFG=C:\EXPCLNT` names its directory
  when it is not beside the programs. A fixed address, gateway and name server can be set instead.
- The right date and time (certificates are checked against the clock) and the time zone (`SET TZ=CET-1`).
- For `https://`, the root certificates: `CACERT.PEM` in the current directory (in the archive: the Mozilla set as
  curl.se extracts it), or `SET EXP_CA_FILE=C:\CERTS\CACERT.PEM`.

Emulators: in DOSBox-X, `[ne2000]` with `ne2000=true`, `nicbase=300`, `nicirq=3`, `backend=slirp`; in QEMU,
`-netdev user,id=n0 -device ne2k_isa,netdev=n0,iobase=0x300,irq=3`. Then the packet driver and the programs.

## Install

Take `expclient-<version>-dos.zip` from the [releases](https://github.com/se7enxweb/exponentialcms-client-dos/releases)
and unpack it (it holds the directory `EXPCLNT` with 8.3 names: the programs, `CWSDPMI.EXE`, `WATTCP.CFG`,
`CACERT.PEM`, `README.TXT` and the licenses). `expclient-<version>-dos-dev.zip` has the libraries (`libexpclient.a`,
`libexpmbedtls.a`), the headers and the example sources for your own programs.

Version 0.0.2:

- [expclient-0.0.2-dos.zip](https://exponential.gateway.scarf.sh/exponentialcms-client-dos/v0.0.2/expclient-0.0.2-dos.zip)
- [expclient-0.0.2-dos-dev.zip](https://exponential.gateway.scarf.sh/exponentialcms-client-dos/v0.0.2/expclient-0.0.2-dos-dev.zip)

The links of every version are in its release notes. A download link has the form
`https://exponential.gateway.scarf.sh/exponentialcms-client-dos/v<version>/<file>`: it redirects to the file of
the GitHub release and counts the download in the project's download statistics.

## Getting started

```
EXPCAT https://www.example.com version
EXPCAT https://www.example.com children 2
EXPCAT https://www.example.com location 89
EXPCAT https://www.example.com search dos 10
EXPCAT https://www.example.com resolve /About
EXPREAD https://www.example.com 2
```

`SET EXP_API_KEY=expk_...` sends an API key; `SET EXP_SITEACCESS=<name>` picks a siteaccess. Text is shown in code
page 437 (characters it lacks become `?`); written to a file, it stays UTF-8.

In `EXPREAD`, Up/Down, PgUp/PgDn, Home/End move through the list, Enter reads the item (scroll with the arrows),
Right or C in the text opens the item's children, Esc or Backspace goes back, Esc in the list leaves.

The C API is the one of the Amiga and Win32 clients (`exp_client.h`): see the
[Win32 client's README](https://github.com/se7enxweb/exponentialcms-client-win32#in-your-program). Link with
`-lexpclient -lexpmbedtls -lwatt` (or `-lexpclient -lwatt` without TLS); `exp_utf8_to_cp437()`
(`exp_cp437.h`) converts a string for the screen.

## TLS on DOS

DOS has no source of random numbers. `src/exp_seed.c` collects the jitter between the 8253/8254 timer, the BIOS
clock and, on a Pentium, the CPU's time stamp counter, mixes it with SHA-256 and seeds Mbed TLS's CTR_DRBG with it.
On real hardware that is unpredictable enough to read a public site; in an emulator it is weaker. The connection is
encrypted and the server's certificate and name are checked, but secrets sent from DOS should not be treated as
strongly protected.

Mbed TLS is used, not wolfSSL: wolfSSL is under the GPL version 3, and Watt-32's license (free use in programs given
away or sold, no redistribution of modified library code without permission) is not compatible with it, so binaries
linking the two could not be distributed. Mbed TLS (Apache-2.0) has no such conflict, and the build without TLS is
there for machines too slow for it.

## Build

On a Linux x86_64 host (GitHub's Ubuntu runners in CI):

```bash
scripts/fetch-deps.sh          # the DJGPP cross compiler (GCC 12.2), Watt-32 2.2.11, Mbed TLS 3.6.8, CWSDPMI, cacert.pem
scripts/ci-build.sh tls        # build/dos/EXPCAT.EXE, EXPREAD.EXE, libexpclient.a, libexpmbedtls.a
scripts/ci-build.sh plain      # build/dos-plain/: without TLS
scripts/package.sh             # build/dist/expclient-<version>-dos.zip and -dos-dev.zip
make TARGET=host && make TARGET=host test    # the core as strict C89 and the fixture tests, on the host
```

`fetch-deps.sh` checks each download against its SHA-256. The Makefile also builds with DJGPP on DOS itself
(`make TARGET=dos CROSS= WATT=C:/WATT MBEDTLS=C:/MBEDTLS`).

## How it is tested

Cross-compiling only, on GitHub-hosted runners: nothing runs on DOS, in an emulator or on a server of ours. CI builds
both variants with DJGPP and keeps the zip archives as artifacts; on the runner itself, the portable core is checked
as strict C89, and the JSON parser, the generated decoders and the code page 437 table read fixtures.

## Future work: 16-bit real mode

A real-mode build for 8088 to 286 machines would use [mTCP](https://www.brutman.com/mTCP/) and Open Watcom, with the
same C89 core (it allocates in small blocks and needs no 32-bit pointers beyond `long`). It would speak `http://`
only: no maintained TLS library fits in 640 KB with room for a certificate store. It is not built.

## The shared core

`src/exp_json.c`, `src/exp_client.c`, `src/exp_internal.h`, `include/exponential/exp_json.h` and
`scripts/generate.py` are copies of the Amiga client's (its tag v0.0.1), with the two changes the
[Win32 client](https://github.com/se7enxweb/exponentialcms-client-win32#the-shared-core) describes; `src/exp_api.c`
and `include/exponential/exp_api.h` are what the same generator writes. `src/exp_net_mbedtls.c`, `src/exp_seed.c`
and `config/exp_mbedtls_config.h` are the same files as in the Win32 client.

## The contract, and your own classes

The Contract workflow takes the kernel's current contract every day, validates it as OpenAPI 3.1, regenerates the C
layer and opens a pull request; CI fails when the committed C layer differs from what the contract generates. A
site's own content classes are in its document (`/api/openapi.json`); run `scripts/generate.py` with that file to
generate structs for them as well.

## More

- The headless guide: [doc/eng-us/headless](https://github.com/se7enxweb/exponential/tree/main/doc/eng-us/headless)
  in the kernel repository, and [eZpedia: Exponential headless](https://ezpedia.exponential.earth/en/exp/headless).

## Other clients

The same contract, generated for other platforms. The contract itself is described in the
[headless guides](https://github.com/se7enxweb/exponential/tree/main/doc/eng-us/headless) and on
[eZpedia](https://ezpedia.exponential.earth/en/exp/headless).

- **TypeScript**: typed client for browsers, Node.js and edge runtimes. `npm install @exponentialcms/client-typescript` from [npm](https://www.npmjs.com/package/@exponentialcms/client-typescript), source [exponentialcms-client-typescript](https://github.com/se7enxweb/exponentialcms-client-typescript).
- **Dart and Flutter**: client for Dart and Flutter apps on every Flutter platform. `dart pub add exponentialcms_client` from [pub.dev](https://pub.dev/packages/exponentialcms_client), source [exponentialcms-client-dart](https://github.com/se7enxweb/exponentialcms-client-dart).
- **PHP**: client for PHP applications. `composer require se7enxweb/exponentialcms-client-php` from [Packagist](https://packagist.org/packages/se7enxweb/exponentialcms-client-php), source [exponentialcms-client-php](https://github.com/se7enxweb/exponentialcms-client-php).
- **Python**: client for Python, also from PyQt and PyGObject applications. `pip install exponentialcms-client` from [PyPI](https://pypi.org/project/exponentialcms-client/), source [exponentialcms-client-python](https://github.com/se7enxweb/exponentialcms-client-python).
- **Swift and Objective-C**: Swift package for Linux and Apple platforms, with an Objective-C bridge and SwiftUI examples. `.package(url: "https://github.com/se7enxweb/exponentialcms-client-swift.git", from: "0.0.2")` from [Swift Package Index](https://swiftpackageindex.com/se7enxweb/exponentialcms-client-swift), source [exponentialcms-client-swift](https://github.com/se7enxweb/exponentialcms-client-swift).
- **.NET (C#)**: client for .NET 8 and .NET Standard 2.0 (.NET Framework 4.6.2+, Unity, MAUI). `dotnet add package ExponentialCMS.Client` from [NuGet](https://www.nuget.org/packages/ExponentialCMS.Client), source [exponentialcms-client-dotnet](https://github.com/se7enxweb/exponentialcms-client-dotnet).
- **PowerShell**: module on the .NET client for Windows PowerShell 5.1 and PowerShell 7. `Install-Module ExponentialCMS` from [PowerShell Gallery](https://www.powershellgallery.com/packages/ExponentialCMS), source [exponentialcms-powershell](https://github.com/se7enxweb/exponentialcms-powershell).
- **Rust**: async client on reqwest and Tokio, with an optional blocking feature ([docs.rs](https://docs.rs/exponentialcms-client/0.0.1/exponentialcms_client/)). `cargo add exponentialcms-client` from [crates.io](https://crates.io/crates/exponentialcms-client), source [exponentialcms-client-rust](https://github.com/se7enxweb/exponentialcms-client-rust).
- **Go**: client on the standard library's net/http. `go get github.com/se7enxweb/exponentialcms-client-go@v0.0.1` from [pkg.go.dev](https://pkg.go.dev/github.com/se7enxweb/exponentialcms-client-go), source [exponentialcms-client-go](https://github.com/se7enxweb/exponentialcms-client-go).
- **Zig**: native client on std.http.Client and std.json for Zig 0.17 and 0.16. `zig fetch --save git+https://github.com/se7enxweb/exponentialcms-client-zig#v0.0.1` from [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-zig/releases), source [exponentialcms-client-zig](https://github.com/se7enxweb/exponentialcms-client-zig).
- **WebAssembly (WASI)**: WASI 0.2 component built from the Rust client on wasi-http, for wasmtime, jco (Node.js and browsers), Spin and wasmCloud. `wkg oci pull ghcr.io/se7enxweb/exponentialcms-client-wasm:0.0.1` from [GitHub Container Registry](https://github.com/se7enxweb/exponentialcms-client-wasm/pkgs/container/exponentialcms-client-wasm), source [exponentialcms-client-wasm](https://github.com/se7enxweb/exponentialcms-client-wasm).
- **Kotlin and Java**: client for Android (API 24+) and the JVM (11+). `implementation("earth.exponential:exponentialcms-client:0.0.1")` from [Maven Central](https://central.sonatype.com/artifact/earth.exponential/exponentialcms-client), source [exponentialcms-client-kotlin](https://github.com/se7enxweb/exponentialcms-client-kotlin).
- **Java**: pure Java client for Java 11+ on java.net.http and Jackson, synchronous and CompletableFuture, with a JPMS module. `implementation("earth.exponential:exponentialcms-client-java:0.0.1")` from [Maven Central](https://central.sonatype.com/artifact/earth.exponential/exponentialcms-client-java), source [exponentialcms-client-java](https://github.com/se7enxweb/exponentialcms-client-java).
- **Ruby**: client for Ruby 3.1+ on Faraday 2. `gem install exponentialcms-client` from [RubyGems](https://rubygems.org/gems/exponentialcms-client), source [exponentialcms-client-ruby](https://github.com/se7enxweb/exponentialcms-client-ruby).
- **Elixir and Erlang**: client on Req and Finch with Telemetry events, and the module exponentialcms for Erlang and rebar3. `{:exponentialcms_client, "~> 0.0.1"}` from [Hex](https://hex.pm/packages/exponentialcms_client), source [exponentialcms-client-elixir](https://github.com/se7enxweb/exponentialcms-client-elixir).
- **Lua**: client for Lua 5.1 to 5.4 and LuaJIT, on OpenResty (lua-resty-http), LuaSocket and Neovim. From [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-lua/releases), source [exponentialcms-client-lua](https://github.com/se7enxweb/exponentialcms-client-lua).
- **Perl**: CPAN distribution for Perl 5.16 and later, on HTTP::Tiny, LWP or Mojo::UserAgent. From [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-perl/releases), source [exponentialcms-client-perl](https://github.com/se7enxweb/exponentialcms-client-perl).
- **Tcl**: package for Tcl 8.6 and 9, on the http and tls packages. From [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-tcl/releases), source [exponentialcms-client-tcl](https://github.com/se7enxweb/exponentialcms-client-tcl).
- **R**: R package on httr2, with content lists as data frames (tibbles when installed). From [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-r/releases), source [exponentialcms-client-r](https://github.com/se7enxweb/exponentialcms-client-r).
- **Julia**: Julia package ExponentialCMS on HTTP.jl and JSON3, with typed results. From [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-julia/releases), source [exponentialcms-client-julia](https://github.com/se7enxweb/exponentialcms-client-julia).
- **D**: DUB package on Phobos (std.net.curl, std.json) for DMD and LDC on Linux, macOS and Windows. From [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-d/releases), source [exponentialcms-client-d](https://github.com/se7enxweb/exponentialcms-client-d).
- **C++/Qt**: library for KDE and other Qt 5 and Qt 6 applications, built with CMake. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-qt/releases), source [exponentialcms-client-qt](https://github.com/se7enxweb/exponentialcms-client-qt).
- **Vala/GObject**: library for GNOME applications, built with Meson. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-vala/releases), source [exponentialcms-client-vala](https://github.com/se7enxweb/exponentialcms-client-vala).
- **Haiku**: native C++ on the Network Kit, with a HaikuPorts recipe. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-haiku/releases), source [exponentialcms-client-haiku](https://github.com/se7enxweb/exponentialcms-client-haiku).
- **Amiga**: C89 library for AmigaOS 3.x with HTTPS through AmiSSL, also AmigaOS 4.x and MorphOS, as LHA archives. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-amiga/releases), source [exponentialcms-client-amiga](https://github.com/se7enxweb/exponentialcms-client-amiga).
- **C++/WinRT**: header-only client for Windows 10 1809+ desktop and packaged apps, with a vcpkg port. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-cppwinrt/releases), source [exponentialcms-client-cppwinrt](https://github.com/se7enxweb/exponentialcms-client-cppwinrt).
- **C++**: standard C++17 library on libcurl and nlohmann/json for Linux, macOS and Windows, with a CMake package, pkg-config, a vcpkg port and a Conan recipe. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-cpp/releases), source [exponentialcms-client-cpp](https://github.com/se7enxweb/exponentialcms-client-cpp).
- **C for Windows**: WinHTTP client from Windows 7 SP1 to 11, with a legacy build for Windows 2000 to Vista. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-win32/releases), source [exponentialcms-client-win32](https://github.com/se7enxweb/exponentialcms-client-win32).
- **C for DOS** (this repo): client for 32-bit DOS with DJGPP and Watt-32, TLS through Mbed TLS. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-dos/releases), source [exponentialcms-client-dos](https://github.com/se7enxweb/exponentialcms-client-dos).
- **C for POSIX and embedded systems**: libexponentialcms for Linux, the BSDs, macOS and illumos (libcurl or Mbed TLS) and for ESP-IDF, Zephyr and FreeRTOS with lwIP, with expcat and the curses reader expread; the canonical copy of the shared C core. From [GitHub releases](https://exponential.gateway.scarf.sh/exponentialcms-client-c/releases), source [exponentialcms-client-c](https://github.com/se7enxweb/exponentialcms-client-c).
- **COBOL**: batch programs on fixed-length records generated from the contract: GnuCOBOL 3.x on libexponentialcms (Linux, the BSDs, macOS, Windows) and a z/OS Enterprise COBOL set on the Client Web Enablement Toolkit (HWTHTTP, HWTJSON). From [GitHub releases](https://github.com/se7enxweb/exponentialcms-client-cobol/releases), source [exponentialcms-client-cobol](https://github.com/se7enxweb/exponentialcms-client-cobol).
- **Scala**: client for Scala 3 and 2.13 on sttp client 4 and circe, for any sttp backend (JDK HTTP client, Futures, cats-effect, ZIO). `libraryDependencies += "earth.exponential" %% "exponentialcms-client-scala" % "0.0.1"` from [Maven Central](https://central.sonatype.com/artifact/earth.exponential/exponentialcms-client-scala_3), source [exponentialcms-client-scala](https://github.com/se7enxweb/exponentialcms-client-scala).
- **Flutter example**: a reader app built on the Dart client, source [exponentialcms-example-flutter](https://github.com/se7enxweb/exponentialcms-example-flutter).
- **Swift server example**: a Vapor web server that renders a site and serves JSON for apps, built on the Swift client, source [exponential-swift-server](https://github.com/se7enxweb/exponential-swift-server).

### Tools

- **Command line and shells**: `exp`, the content tree as a file system, with an interactive shell and completion for bash, zsh and fish. `pipx install exponentialcms-cli` from [PyPI](https://pypi.org/project/exponentialcms-cli/), source [exponentialcms-cli](https://github.com/se7enxweb/exponentialcms-cli).
- **DuckDB extension**: table functions exp_children, exp_search, exp_content, exp_resolve and exp_classes, with filter pushdown, paging and secrets. From [GitHub releases](https://github.com/se7enxweb/exponentialcms-duckdb/releases), source [exponentialcms-duckdb](https://github.com/se7enxweb/exponentialcms-duckdb).
- **PostgreSQL foreign data wrapper**: foreign tables exp_locations, exp_content and exp_search, IMPORT FOREIGN SCHEMA per content class, qual and LIMIT pushdown. From [GitHub releases](https://github.com/se7enxweb/exponentialcms-pg-fdw/releases), source [exponentialcms-pg-fdw](https://github.com/se7enxweb/exponentialcms-pg-fdw).

<img referrerpolicy="no-referrer-when-downgrade" src="https://static.scarf.sh/a.png?x-pxid=869297bb-1dda-405a-a9e2-5536a4422dde" alt="" />

## Versions

The first version was 0.0.1; the current one is in `VERSION`. A version is a tag `v<version>` on `main`; a published version is never
changed or replaced.

## Licensing

MIT OR LGPL-2.1-or-later OR GPL-2.0-or-later, at your choice. See [LICENSING.md](LICENSING.md). The release archives
also contain Mbed TLS (Apache-2.0), Watt-32 (its own license: free use in distributed programs), CWSDPMI (free
redistribution of the unmodified program) and `CACERT.PEM` (MPL-2.0); their texts are in the archive. None of them
is part of this repository.
