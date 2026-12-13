# The Linux Wi-Fi stack

Background for libwlnk contributors on how Wi-Fi works in Linux.
This page describes Linux itself, not libwlnk.

## The stack at a glance

```mermaid
flowchart TB
    subgraph userspace["Userspace"]
        managers["Network managers<br/>NetworkManager, systemd-networkd, ConnMan"]
        daemons["Daemons<br/>wpa_supplicant, iwd, hostapd"]
        tools["Tools<br/>iw, ip"]
        capture["Capture<br/>libpcap, tcpdump, Wireshark"]
    end

    subgraph kernel["Kernel"]
        cfg80211["Wi-Fi configuration<br/>cfg80211"]
        netcore["Network core<br/>Interfaces, IP, packet sockets"]
        mac80211["MAC in software<br/>mac80211"]
        softmac["Soft-MAC drivers<br/>iwlwifi, ath9k–ath12k, mt76, rtw88/89"]
        fullmac["Full-MAC drivers<br/>brcmfmac, mwifiex"]
    end

    subgraph hardware["Hardware & firmware"]
        softdev["Soft-MAC Wi-Fi device"]
        fulldev["Full-MAC Wi-Fi device"]
    end

    managers -->|D-Bus| daemons
    managers -->|rtnetlink| netcore
    daemons -->|nl80211| cfg80211
    tools -->|nl80211| cfg80211
    tools -->|rtnetlink| netcore
    capture -.->|packet sockets| netcore

    cfg80211 --> mac80211
    cfg80211 ---> fullmac
    netcore -.-> mac80211
    netcore -..-> fullmac
    mac80211 --> softmac
    softmac --> softdev
    fullmac --> fulldev
```

Solid arrows are for device configuration.
Dotted arrows are for frames.

- **Hardware:** This is the Wi-Fi physical device. It is a radio with its own firmware. On a full-MAC device the firmware also runs the 802.11 MAC, on a soft-MAC it does not do the MAC layer.
- **Kernel:** Drivers talk to the device. Soft-MAC drivers leave the 802.11 MAC to `mac80211`, while full-MAC devices run it in their firmware. `cfg80211` is the configuration layer over every Wi-Fi driver. The network core makes each Wi-Fi interface an ordinary network interface.
- **Userspace:** The 802.11 daemons run the parts of the protocol that live outside the kernel. Network managers decide which network to use and configure IP addresses. Tools and capture programs act for a user.
- **Between kernel and userspace:** The `nl80211` protocol configures Wi-Fi, and `rtnetlink` manages interfaces and IP. Finally, packet sockets carry frames.

## The objects

The `cfg80211` layer describes Wi-Fi hardware with a few objects.
These are the names `iw`, `sysfs` and the `nl80211` API use.

```mermaid
classDiagram
    direction LR
    class wiphy {
        index
        name: phy0
    }
    class radio {
        index
        frequency ranges
    }
    class wdev {
        wdev id
        interface type
    }
    class netdev {
        ifindex
        name: wlan0
    }
    wiphy "1" *-- "1..*" radio
    wiphy "1" *-- "*" wdev
    wdev "1" -- "0..1" netdev
```

- **wiphy (phy):** One physical Wi-Fi device as `cfg80211` sees it. Usually shown as `phy0`, `phy1` and so on. It holds everything the device supports: bands, channels, interface types and which of them can run together.
- **radio:** A part of a wiphy that tunes on its own. Since kernel 6.11 a wiphy can list several radios, so that one device can work on several channels at once. A wiphy that lists none has exactly one radio.
- **wdev (wireless interface):** This is a virtual interface created on a wiphy. The wdev has a type such as `station` or `monitor`. A wiphy can have several wdev at once, within the combinations it supports.
- **netdev (network interface):** The network core's side of a wdev, with an ifindex and a name like `wlan0`. It's what carries traffic and can be brought up or down. A few wdev types, such as P2P-device and NAN, have no netdev.

### Interface types

| Type | Description | netdev |
|---|---|---|
| Station / Managed | Joins an access point | yes |
| AP | Acts as an access point | yes |
| Monitor | Receives every frame the radio hears | yes |
| Mesh point | Joins an 802.11s mesh | yes |
| Ad hoc (IBSS) | Joins a network without an access point | yes |
| P2P client, P2P GO | Wi-Fi Direct client and group owner | yes |
| P2P device | Manages Wi-Fi Direct discovery | no |
| NAN | Wi-Fi Aware (Neighbor Awareness Networking) | no |

There are a few more specialised types: AP VLAN, WDS, OCB, NAN data and PD.
