# Conventions

The rules libwlnk follows, and why.
How to build and test is in [Building and testing](building.md).

## Version source

The version of the software is derived from the tags used in the git repository.

The library's soname is derived from the major version: `libwlnk.so.X`.

## Version format

The full version looks like this:

```
X.Y.Z+N.g<hash>.dirty
```

For example, `1.4.2+7.g3f9c2a1b8d4e.dirty`.
It follows [Semantic Versioning](https://semver.org/).

| Field | Meaning |
|---|---|
| `X` | Major version |
| `Y` | Minor version |
| `Z` | Patch version |
| `+` | Build metadata separator |
| `N` | Number of commits since the last tag |
| `g<hash>` | The commit hash (12 characters) |
| `.dirty` | The source had uncommitted changes |

A tagged release with no local changes has no build metadata, so its version is just `X.Y.Z`.

The `meson_version.sh` script computes the version when the build is configured.
A shallow clone without tags gets `0.0.0+N.g<hash>`.

## Version increment policy

| Field | Condition |
|---|---|
| `X` | Update when the public API or ABI changes making it incompatible |
| `Y` | Update when functionality is added but compatibility is preserved |
| `Z` | Update when only fixes are made |

Incrementing a field resets the fields to its right to 0.

## API standards

The public API follows these rules.

- Functions return a `wlnk_err_t` if the operation can fail.
- Function results go through the last parameter.
- Function results are set to NULL on failure.
- The library keeps no hidden state, such as a context object.
- Lists are NULL-terminated arrays, with an optional count.
- Free functions take the address of the pointer and set it to NULL.
- Passing NULL to free functions does nothing.


## Code style

- Public functions start with `wlnk_`.
- Static functions start with an underscore, such as `_phy_destroy`.
