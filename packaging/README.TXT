EXPCLNT 0.0.1 - the Exponential content REST API client for DOS
================================================================

EXPCAT and EXPREAD read an Exponential site over its content REST API
(/api/content/v1) from DOS: 32-bit protected mode (DJGPP), TCP/IP through
Watt-32 and a packet driver, HTTPS with TLS 1.2 and 1.3 through Mbed TLS.

  EXPCAT.EXE    the command line: version, content, location, children,
                search, resolve
  EXPREAD.EXE   a text-mode reader (80x25): the children of a location,
                arrow keys to move, Enter to read, Backspace to go up
  EXPCATP.EXE   EXPCAT without TLS (http:// only; smaller and faster,
  EXPREADP.EXE  EXPREAD    for a 386 or a site on the local network)
  CWSDPMI.EXE   the DPMI host the programs need under plain DOS
  WATTCP.CFG    network settings (DHCP), see below
  CACERT.PEM    the root certificates for https:// (Mozilla, 2026-12-03)

What you need
-------------

- A 386 or better with a 387 (or the DJGPP emulator EMU387.DXE and
  SET 387=N); a 486 or better is recommended, and for https:// a fast 486
  or a Pentium: a TLS handshake (RSA or ECC with 2048-bit and 256-bit keys)
  takes seconds on a 486/33.
- 4 MB of RAM or more.
- MS-DOS 5 or later, FreeDOS, or a DOS box with DPMI (Windows 9x, DOSBox-X).
  Under plain DOS, CWSDPMI.EXE must be in the program's directory or on the
  PATH.
- A packet driver for the network card, loaded before the programs: for an
  NE2000 (and the NE2000 of DOSBox-X and QEMU), NE2000.COM from the Crynwr
  collection:  NE2000 0x60 3 0x300
- WATTCP.CFG (included: DHCP). SET WATTCP.CFG=C:\EXPCLNT names its
  directory when it is not beside the programs.
- The right date and time: certificates are checked against the clock.
  Set the time zone too, e.g. SET TZ=CET-1 or SET TZ=EST5.

Getting started
---------------

  EXPCAT https://www.example.com version
  EXPCAT https://www.example.com children 2
  EXPCAT https://www.example.com location 89
  EXPCAT https://www.example.com search dos 10
  EXPCAT https://www.example.com resolve /About
  EXPREAD https://www.example.com 2

SET EXP_API_KEY=expk_... sends an API key (without one the requests run as
the anonymous user); SET EXP_SITEACCESS=<name> picks a siteaccess;
SET EXP_CA_FILE=C:\CERTS\CACERT.PEM names another root certificate file
(by default CACERT.PEM in the current directory).

Emulators
---------

DOSBox-X: in the [ne2000] section of its configuration, ne2000=true,
nicbase=300, nicirq=3, backend=slirp; then NE2000 0x60 3 0x300 and the
programs. QEMU: -netdev user,id=n0 -device ne2k_isa,netdev=n0,iobase=0x300,irq=3.

About TLS on DOS
----------------

DOS has no source of random numbers. The programs seed Mbed TLS's generator
from the jitter between the timer chip and the CPU (and the CPU's time stamp
counter on a Pentium). On real hardware that is unpredictable enough to read
a public site; in an emulator it is weaker. The connection is encrypted and
the server's certificate is checked, but do not treat secrets sent from DOS
as strongly protected.

Licenses
--------

The client: MIT OR LGPL-2.1-or-later OR GPL-2.0-or-later, at your choice
(LICENSE.TXT, LICLGPL.TXT, LICGPL2.TXT). Mbed TLS 3.6.8: Apache License 2.0
(MBEDTLS.TXT). Watt-32 2.2.11 (DJGPP's build): WATT32.TXT; it may be used in
programs given away or sold as executables.
CWSDPMI: CWSDPMI.DOC. CACERT.PEM: Mozilla Public License 2.0.

Source, other versions and the guide:
  https://github.com/se7enxweb/exponentialcms-client-dos
