# Building and testing

How to build and test libwlnk.
The rules the project follows are in [Conventions](conventions.md).

## Requirements

You need Meson and a C compiler.
Everything else the project requires (the Meson version, the C standard, the platform) is declared in [`meson.build`](../meson.build), and `meson setup` reports what's missing.

## Building

```sh
git clone https://github.com/antoniovazquezblanco/libwlnk.git
cd libwlnk
meson setup build
meson compile -C build
```

Clone with full history otherwise a shallow clone without tags gets a wrong version.

The source can also come from a release tarball made with `meson dist`, or from a GitHub "Source code" download.
A plain copy of the files doesn't build, because it carries no version.

## Testing

```sh
meson test -C build
```

