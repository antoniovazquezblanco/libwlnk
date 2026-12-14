# libwlnk

[![CI](https://github.com/antoniovazquezblanco/libwlnk/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/antoniovazquezblanco/libwlnk/actions/workflows/ci.yml)
[![License: BSD-3-Clause](https://img.shields.io/badge/License-BSD_3--Clause-blue.svg)](LICENSE)

Safe, restorable monitor mode for Linux Wi-Fi.

libwlnk is a C library that gets you a tuned monitor interface and puts the system back exactly as it found it, even after a crash.
It replaces the `iw`/`ip`/`nmcli` subprocess glue that Wi-Fi tools hand-roll today.

This does not move frames and does not parse them.
A claimed interface is an ordinary monitor interface, so capture with libpcap, a packet socket, or whatever your programming language already has.

See the [documentation](docs/README.md) for background on the Linux Wi-Fi stack, how to build and test libwlnk, and the project conventions.
