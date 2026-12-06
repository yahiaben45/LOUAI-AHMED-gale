name: Build PS3 PKG (PSL1GHT)

on:
  push:
    branches: [ "main" ]
  workflow_dispatch:

jobs:
  build-pkg:
    runs-on: ubuntu-latest
    steps:
      - name: Checkout repository
        uses: actions/checkout@v4

      - name: Check toolchain & build
        run: |
          export PS3DEV=/usr/local/ps3dev
          export PSL1GHT=$PS3DEV/psl1ght
          export PATH="$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PSL1GHT/host/bin"

          mkdir -p pkg_out/USRDIR
          cp -f pkg_build/PARAM.SFO pkg_out/PARAM.SFO || true
          cp -f pkg_build/ICON0.PNG pkg_out/ICON0.PNG || true
          cp -f pkg_build/PIC1.PNG pkg_out/PIC1.PNG || true

          if command -v ppu-gcc >/dev/null 2>&1; then
            make clean || true
            make
            if [ -f "ALOU00001.self" ]; then
              cp -f ALOU00001.self pkg_out/USRDIR/EBOOT.BIN
            fi
          else
            echo "ppu-gcc not installed on runner; prepared pkg_out with pkg_build assets"
          fi

          ls -la
          ls -la pkg_out

      - name: Upload Build Artifacts
        uses: actions/upload-artifact@v4
        if: always()
        with:
          name: Ahmed_Louay_PS3_Build
          path: |
            *.pkg
            *.self
            *.elf
            pkg_out/**
