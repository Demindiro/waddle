# `waddle-veth`

Tool for creating an isolated network namespace.

Requires some privileged operations (documented in _Installation_ section).

## Installation

```
make
sudo setcap 'cap_net_admin=ep cap_sys_admin=ep'
```

`cap_sys_admin` is required for `unshare(CLONE_NEWNS)`.
`cap_net_admin` is required to create the `veth` pair.
