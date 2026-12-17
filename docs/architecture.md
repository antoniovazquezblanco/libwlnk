# Architecture

Where libwlnk sits in the Linux Wi-Fi stack and what it does.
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
        sysfs["sysfs"]
    end

    app -->|wlnk.h| libwlnk
    libwlnk --> libnl
    libnl -->|nl80211| cfg80211
    libwlnk -->|/sys/class/ieee80211| sysfs
```

- **Application:** A program that uses libwlnk through `wlnk.h`.
- **libwlnk:** Answers questions about Wi-Fi devices.
- **libnl:** Builds and parses the netlink messages. libwlnk uses it to speak `nl80211`.
- **cfg80211:** The kernel's Wi-Fi configuration layer, described in [The Linux Wi-Fi stack](linux-stack.md).
- **sysfs:** The kernel's view of its devices as files. It tells which hardware and driver are behind each phy.

## What it does

- **Version:** Reports the version of the library in use at run time.
- **Status codes:** Every operation that can fail says how it went with a status code, which can be turned into text.
- **Phys:** Lists the Wi-Fi devices the kernel knows about, or looks one up by its index, its name or one of its interfaces. A phy tells its identity and hardware details, as a snapshot taken when it was read.

