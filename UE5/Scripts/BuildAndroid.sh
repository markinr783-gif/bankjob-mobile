#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
PROJECT="${PROJECT_DIR}/BadThefAuto.uproject"
ENGINE_ROOT="${UE_5_9_ROOT:-}"
if [[ -z "${ENGINE_ROOT}" ]]; then
  echo "ERROR: set UE_5_9_ROOT to your Unreal Engine 5.9 installation directory." >&2
  exit 2
fi
UAT="${ENGINE_ROOT}/Engine/Build/BatchFiles/RunUAT.sh"

[[ -s "${PROJECT}" ]] || { echo "ERROR: Unreal project not found: ${PROJECT}" >&2; exit 1; }
MAP_FILE="${PROJECT_DIR}/Content/Maps/BankPrologue.umap"
[[ -s "${MAP_FILE}" ]] || { echo "ERROR: Game map is missing: ${MAP_FILE}. Open UE 5.9 and run Content/Python/CreateBankPrologueMap.py before packaging." >&2; exit 3; }
[[ -x "${UAT}" ]] || { echo "ERROR: RunUAT.sh not found or not executable: ${UAT}" >&2; exit 2; }

"${UAT}" BuildCookRun \
  -project="${PROJECT}" \
  -noP4 \
  -platform=Android \
  -clientconfig=Development \
  -cook -build -stage -pak -package -archive \
  -archivedirectory="${PROJECT_DIR}/Build/Android" \
  -cookflavor=ASTC \
  -utf8output

echo "Android Development package archived under ${PROJECT_DIR}/Build/Android"
