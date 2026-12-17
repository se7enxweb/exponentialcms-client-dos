# Changelog

## 0.0.2

- Updated: The client is generated from the kernel's core contract `share/api/exponential-core.openapi.json`
  (schema `32822b8b68a6`, published by se7enxweb/exponential since `d867300022`, before `da5fb4df49c5`), the read API with the editorial, media and access feature sets. The scripts take
  `CONTRACT=core|extended` (default core).
- Added: The operations of the editorial, media and access feature sets: drafts, versions, diff, locks, locations,
  translations, approval, scheduling, preview tokens, uploads, image aliases and focal points, access checks.
- Updated: `GET /resolve` takes `urlAlias`; `path` is deprecated and still accepted.
- Updated: `Content` is one object schema instead of an `allOf`, every cacheable GET takes `If-None-Match`, and eztags
  fields carry `<field>_tags`.
- Updated: `exp_resolve_path` takes `url_alias` before the deprecated `path`; `expcat resolve` passes the address as
  both, so it reads the same content from kernels before the 6.0.15 contract and current ones.

## 0.0.1

- Added: The DOS client of the content REST API `/api/content/v1`: a C library for 32-bit protected mode (DJGPP)
  whose value types and operations (`exp_api.h`, `exp_api.c`) are generated from the kernel's core contract
  (OpenAPI 3.1, schema da5fb4df49c5) by `scripts/generate.py`, with the JSON parser and the HTTP/1.1 client of the
  Amiga client.
- Added: TCP/IP through Watt-32 and a packet driver, HTTPS with TLS 1.2 and 1.3 through Mbed TLS 3.6 and the Mozilla
  root certificates in `CACERT.PEM`, seeded from the jitter of the PC's timers; a build without TLS for `http://`.
- Added: `EXPCAT.EXE`, a command line example (version, content, location, children, search, resolve), and
  `EXPREAD.EXE`, a text-mode reader (80x25) that lists a location's children and shows an item's title and text, in
  code page 437.
- Added: CI cross-compiles with DJGPP on GitHub-hosted runners, checks the portable core as strict C89, reads fixtures
  of the contract with the parser and the decoders, and checks that the generated C layer is current; the Contract
  workflow regenerates it from the kernel's current contract. A release carries the programs with CWSDPMI, WATTCP.CFG
  and the root certificates in one zip archive, and the library in another.
