from pathlib import Path

Import("env")

# Generate the OSHE variant without editing the pinned FreeInk checkout.
project = Path(env.subst("$PROJECT_DIR"))
hardware = project / "freeink-sdk" / "libs" / "hardware"
output = Path(env.subst("$BUILD_DIR")) / "oshe_freeink"
output.mkdir(parents=True, exist_ok=True)


def generate_board_config(edits):
    name = "BoardConfig.h"
    source = (hardware / "BoardConfig" / "include" / name).read_text(encoding="utf-8")
    for original, replacement in edits:
        if source.count(original) != 1:
            raise RuntimeError(f"FreeInk SDK changed. Update the OSHE profile integration for {name}: {original!r}")
        source = source.replace(original, replacement)
    target = output / name
    if not target.exists() or target.read_text(encoding="utf-8") != source:
        target.write_text(source, encoding="utf-8")


generate_board_config(
    [
        ("#if !(FREEINK_DEVICE_X4 ||", "#if !(FREEINK_DEVICE_OSHE_READER || FREEINK_DEVICE_X4 ||"),
        (
            "  (FREEINK_DEVICE_M5 || FREEINK_DEVICE_MURPHY",
            "  (FREEINK_DEVICE_OSHE_READER || FREEINK_DEVICE_M5 || FREEINK_DEVICE_MURPHY",
        ),
        (
            "#if FREEINK_DEVICE_X4 || FREEINK_DEVICE_SILKSCREEN",
            "#if FREEINK_DEVICE_OSHE_READER || FREEINK_DEVICE_X4 || FREEINK_DEVICE_SILKSCREEN",
        ),
        ("  DeLink [[deprecated", "  OsheReader,\n  DeLink [[deprecated"),
        (
            "constexpr uint32_t MAX_FRAMEBUFFER_BYTES = cmax(",
            '#include "oshe_reader_profile.h"\n\n'
            "constexpr uint32_t MAX_FRAMEBUFFER_BYTES = cmax(panelBytes(OSHE_READER), cmax(",
        ),
        (
            "FREEINK_DEVICE_E1001 ? panelBytes(SEEED_E1001) : 0u))))))));",
            "FREEINK_DEVICE_E1001 ? panelBytes(SEEED_E1001) : 0u)))))))));",
        ),
        (
            "#if FREEINK_DEVICE_METALIO_EINK4\nconstexpr BoardProfile DEFAULT_DEVICE",
            "#if FREEINK_DEVICE_OSHE_READER\nconstexpr BoardProfile DEFAULT_DEVICE = OSHE_READER;\n"
            "#elif FREEINK_DEVICE_METALIO_EINK4\nconstexpr BoardProfile DEFAULT_DEVICE",
        ),
        (
            "    case Board::SeeedE1001:\n      ACTIVE = SEEED_E1001;\n      break;\n#endif",
            "    case Board::SeeedE1001:\n      ACTIVE = SEEED_E1001;\n      break;\n#endif\n"
            "    case Board::OsheReader:\n      ACTIVE = OSHE_READER;\n      break;",
        ),
    ],
)
include_dirs = [str(output), str(project / "boards")]
env.PrependUnique(CPPPATH=include_dirs)


def prioritize_oshe_profile(build_env, source):
    # PlatformIO prepends library include paths after the pre-build script.
    if build_env["CPPPATH"][:2] != include_dirs:
        build_env.PrependUnique(delete_existing=True, CPPPATH=include_dirs)
    return source


env.AddBuildMiddleware(prioritize_oshe_profile)
