# Changelog

## 0.0.3

- Added: The write operations of the core contract. 0.0.2 generated only its GET operations: the generator skipped
  every operation whose method was not GET, so the editorial, media and access sets were there only as far as they
  read. 0.0.3 generates every operation, GET, POST, PUT, PATCH and DELETE, with its path and query parameters and
  If-None-Match.
- Added: A write operation takes its request body as JSON text, `const char *body_json` (the caller's JSON, sent as
  is with `Content-Type: application/json`; NULL sends no body), after the query parameters. Its answer is decoded
  like a GET answer; a problem answer (`application/problem+json`) comes back through `exp_client_error()` and,
  decoded, through `exp_client_problem()`.
- Updated: The portable core is the one of exponentialcms-client-c 0.0.2 (see its CORE.md): `exp__call()` sends the
  method, the body, `Content-Type`, `Content-Length` and If-None-Match; `exp_client_etag()`,
  `exp_client_not_modified()` (a 304 answer returns NULL), `exp_client_problem()`, `exp_client_request()` (any
  method and path) and `exp_resolve()` (the alias as `urlAlias` and as `path`); list query parameters are a pointer
  and a count, sent comma separated, and boolean ones an `int` (-1: absent). The generator is the canonical one, so
  the generated C layer is identical to that client's.
- Updated: Every cacheable GET takes `if_none_match` as its last argument (pass NULL); programs written for 0.0.2 add
  the NULL. `EXPCAT` and `EXPREAD` do, and `EXPCAT resolve` still sends the address as both `urlAlias` and `path`.
- Added: `exp_net_transport()`, `exp_net_set_ca_file()` and `exp_net_set_ca_pem()` (root certificates from a file
  the program names, or from PEM text in memory, instead of `EXP_CA_FILE` or `CACERT.PEM`).
- Added: `make TARGET=host test` runs the core's HTTP/1.1 against a mock server in memory: a POST with a JSON body
  (method, `Content-Type`, `Content-Length` and body checked), a POST without one, If-None-Match and 304, a comma
  separated list, `/resolve` with `urlAlias` and `path`, and 401, 403 and 404 problems.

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
