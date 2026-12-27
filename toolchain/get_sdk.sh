#!/bin/sh
# Fetch the JieLi AC79 SDK (Apache-2.0) at the revision felucca-bsp tools/get_sdk.sh pins, as a sparse checkout, and
# check the files the package needs by SHA-256 (the same values as that script and tools/build.py). Sources are tried
# in order; each attempt is a fresh clone so a half-fetched promisor remote cannot poison the next.
#   get_sdk.sh DEST
set -e
DEST="$1"; [ -n "$DEST" ] || { echo "get_sdk.sh DEST"; exit 2; }
REV="${SDK_REV:-d179b4484759423312073f5fbb232501aa491047}"      # AC79NN_SDK_V1.2.1_2023-12-13
# gitee.com is JieLi's own home for the SDK; the GitHub mirrors hold the same
# commit (checked: identical hashes of the three package files at this revision). Any source that fails the checks is skipped.
SOURCES="${SDK_URLS:-https://github.com/msr002/fw-AC79_AIoT_SDK.git https://github.com/HQWYFHJQ/fw-AC79_AIoT_SDK.git https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git}"
check() { echo "$2  $1" | sha256sum -c - >/dev/null 2>&1 || { echo "get_sdk: $1 is not the tested file" >&2; return 1; }; }
for url in $SOURCES; do
    echo "get_sdk: $REV from $url"
    rm -rf "$DEST" && mkdir -p "$DEST" && cd "$DEST" && git init -q . \
    && git fetch -q --depth 1 --filter=blob:none "$url" "$REV" \
    && git sparse-checkout init --no-cone \
    && git sparse-checkout set /LICENSE /README.md /cpu/wl82/ /include_lib/ /apps/include_lib/ \
    && git checkout -q FETCH_HEAD \
    && check cpu/wl82/tools/uboot.boot        4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4 \
    && check cpu/wl82/tools/cfg_tool.bin      276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b \
    && check cpu/wl82/tools/cfg/eq_cfg_hw.bin 41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d \
    && check cpu/wl82/liba/btctrler.a         9ef4262444b49171c4a5eab906e3939b1d4943350ac4993c18d8474d01d773de \
    && check cpu/wl82/liba/btstack.a          c3f4ebfade12823c0b160f202bbe626b74bb2dfc5e509a034af965c5da852a2b \
    && rm -rf .git && echo "get_sdk: ok ($url)" && exit 0
    echo "get_sdk: $url failed, next" >&2; sleep 3
done
echo "get_sdk: no source worked" >&2; exit 1
