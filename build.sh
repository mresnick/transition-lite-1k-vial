#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Usage: VIAL_QMK=/path/to/vial-qmk ./build.sh [make options]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); d=keyboards/tab/swagkeys/transition_lite_1k
mkdir -p "${VIAL_QMK:?}/$d"; cp -r "$here/$d/." "$VIAL_QMK/$d/"
for p in "$here"/patches/*.patch; do   # skip patches that are already in
  git -C "$VIAL_QMK" apply --reverse --check "$p" 2>/dev/null || git -C "$VIAL_QMK" apply "$p"
done
make -C "$VIAL_QMK" SKIP_GIT=yes tab/swagkeys/transition_lite_1k:vial "$@"
