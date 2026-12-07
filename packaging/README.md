# Packaging

The scripts here build the same Angy sources for the distributions listed in
the main README.

* `arch/PKGBUILD` — Arch Linux package (builds Angy from the release tarball).
* `rpm/angy.spec` — Fedora/openSUSE spec file.
* `build-packages.sh` — builds the binary once, then produces
  `angy_<version>_amd64.deb`, `angy-<version>-1.x86_64.rpm`,
  `angy-<version>-1-x86_64.pkg.tar.zst` and the portable `Angy-<version>.tar.gz`
  in `dist/`, plus `SHA256SUMS`.

```bash
./packaging/build-packages.sh          # uses the version from CMakeLists.txt
./packaging/build-packages.sh 1.0.0    # or an explicit version
```

Requirements: the Qt 6 development packages with WebEngine, CMake, a C++17
compiler, `ar`, `rpmbuild`, `bsdtar` and `zstd`.

The Windows build is produced separately (cross-compilation with Qt for
Windows); see the release page for the portable archive.
