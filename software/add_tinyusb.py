import os
Import("env")

picosdk_dir = env.PioPlatform().get_package_dir("framework-picosdk")
tusb_src = os.path.join(picosdk_dir, "lib", "tinyusb", "src")

# Compile TinyUSB common, device stack, MIDI driver, and RP2040/RP2350 DCD
env.BuildSources(
    os.path.join("$BUILD_DIR", "TinyUSB"),
    tusb_src,
    src_filter=[
        "+<tusb.c>",
        "+<common/*.c>",
        "+<device/*.c>",
        "+<class/midi/*.c>",
        "+<portable/raspberrypi/rp2040/*.c>",
    ],
)