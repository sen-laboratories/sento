# Cross-building SEN on the Mac

Compiling in an emulated Haiku VM is slow. These scripts compile and link in a Linux container on the Mac with Haiku's own cross
compiler and do in the VM only what needs Haiku (resources, catalogs, attributes). Building everything takes about 70 s from
clean and 40 s when little has changed, one plugin about 10 s.

Needed: OrbStack or Docker, a Haiku VM reachable over ssh with the build dependencies of SEN installed, and the SEN
repositories as sibling folders of `sento`.

    ./setup.sh                                          # once: container, cross compiler, sysroot
    ./build.sh [--clean] [sen-core] [shoji] [plugins] [plugin...]  # default: all

The binaries are put into the scratch tree of the VM (`/Develop/scratch`); `./package.sh` there packages them as they are.
Delete them afterwards: a stray build with a SEN signature may be launched instead of the installed one.

Projects are built side by side (`SEN_CROSS_JOBS`, 4), with no more compilers at once than the Mac has cores. The object files
stay in the container: a source is compiled again only when its command, the compiler or the content of a file that it reads
has changed, never because of a time (`--clean` compiles everything). A dropped ssh connection is tried again.

Two things not to "improve": sharing one ssh connection (`ControlMaster`) hangs with the server of Haiku, and `make -n` in the
VM runs without its dependency files (`DEPENDS=`), which are slow to make and after an edit are made over and over while the
clock of the VM is behind the Mac's.

- `build.sh`     the build: `make -nB` in the VM gives the commands, the container compiles and links, the VM adds the rest
- `compile.sh`   runs inside the container
- `setup.sh`     creates the container `haiku-cross` and builds the toolchain (the gcc version of the current Haiku nightlies)
- `sysroot.sh`   copies headers and libraries of the VM into the container; `build.sh` runs it by itself when the packages or
                 the compiler of the VM changed, run it by hand after installing something outside of `pkgman`

Settings: `SEN_VM_PORT` (2222), `SEN_VM_USER` (user), `SEN_VM_HOST` (localhost). Not covered: Akita (a `jam` build) and sen-oni.
The release flags of sen-core are repeated in `build.sh` from `sen-core/build.sh`: change both together.
