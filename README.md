# Waddle - minimal container tool

Waddle is a very minimal set of programs to create isolated environments on Linux distributions.

It is a specialized tool intended for building programs and running certain finnicky software.
If you have usecases that aren't fulfilled by this tool, consider modifying it to suit your needs.
It is licensed under the CC0 for this purpose.

## Requirements

- A Linux-based distribution with user namespaces enabled.
- GCC 4.8.2 or higher.

## Programs

- `waddle`: the main program. It sets up a new namespace for all namespace types.
  It requires a base directory as root, with an optional overlay directory.
  Requires no privileges whatsoever. Run `waddle --help` for options.
- `waddle-veth`: experimental program for initializing a network namespace with a `veth` device.
  Requires `cap_net_admin` and `cap_sys_admin`.
