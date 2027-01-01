"""Adapt the pinned overlay for WASM builds only."""
from pathlib import Path

port = Path(".ci-registry/ports/sentencepiece/portfile.cmake")
source = port.read_text()
# Emscripten emits JS launchers and WASM modules, not bare native binaries.
# Keep the pairs together instead of looking up individual native tool names.
native = "vcpkg_copy_tools(TOOL_NAMES spm_decode spm_encode spm_export_vocab spm_normalize spm_train AUTO_CLEAN)"
if source.count(native) != 1:
    raise RuntimeError("Unexpected SentencePiece port. Check its tool installation rules.")
port.write_text(source.replace(native, """if(VCPKG_TARGET_ARCHITECTURE STREQUAL "wasm32")
    file(MAKE_DIRECTORY "${CURRENT_PACKAGES_DIR}/tools")
    file(RENAME "${CURRENT_PACKAGES_DIR}/bin" "${CURRENT_PACKAGES_DIR}/tools/${PORT}")
    if(EXISTS "${CURRENT_PACKAGES_DIR}/debug/bin")
        file(MAKE_DIRECTORY "${CURRENT_PACKAGES_DIR}/debug/tools")
        file(RENAME "${CURRENT_PACKAGES_DIR}/debug/bin" "${CURRENT_PACKAGES_DIR}/debug/tools/${PORT}")
    endif()
else()
    """ + native + """
endif()"""))
