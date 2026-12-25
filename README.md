# Fedora 45 family usage system call

The x86-64 `family_usage(pid, &info)` system call reports the number of processes, total threads, and summed resident memory for a process and its descendants. `family_test` exercises the system call from the terminal, and `famgui` displays the totals in a GTK4 process tree.

## Add the system call to Linux

Run this from the repository root with a writable Linux source tree. The script copies the implementation and UAPI header, adds the build rule and declaration, and prints the assigned syscall number.

```sh
python3 scripts/add-syscall.py /path/to/linux > family_nr.txt
```

Build and install that kernel using your Fedora kernel configuration. Keep the stock Fedora kernel as a boot option. Boot the custom kernel before running either client because the assigned number is specific to its syscall table.

## Build and run the clients

```sh
sudo dnf install gcc make pkgconf-pkg-config gtk4-devel
make
nr=$(cat family_nr.txt)
./family_test "$nr"       # self-test, expects 3 processes and 4 threads
./family_test "$nr" "$$"  # query the current shell
FAMILY_NR="$nr" ./famgui  # from a desktop session
```

Use `make family_test` to build just the terminal client.
