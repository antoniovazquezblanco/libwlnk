# Architecture

Where libwlnk sits in the Linux Wi-Fi stack and how it is built inside.
This page describes what is implemented today and grows with the library.

## Where libwlnk sits

```mermaid
flowchart TB
    subgraph userspace["Userspace"]
        app["Application"]
        libwlnk["libwlnk"]
        libnl["libnl"]
    end

    subgraph kernel["Kernel"]
        cfg80211["cfg80211"]
    end

    app -->|wlnk.h| libwlnk
    libwlnk --> libnl
    libnl -->|nl80211| cfg80211
```

- **Application:** A program that uses libwlnk through `wlnk.h`.
- **libwlnk:** Answers questions about Wi-Fi devices. It needs no privileges and keeps no state between calls.
- **libnl:** Builds and parses the netlink messages. libwlnk uses it to speak `nl80211`.
- **cfg80211:** The kernel's Wi-Fi configuration layer, described in [The Linux Wi-Fi stack](linux-stack.md).

## What it does

- **Phys:** `wlnk_phy_list()` lists the phys the kernel knows about, with their index and name.
- **Status codes:** Operations return a `wlnk_err_t`, and `wlnk_strerror()` describes it.
- **Version:** `wlnk_version()` returns the version of the library in use.

