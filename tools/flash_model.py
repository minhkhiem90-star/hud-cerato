# PlatformIO: nap kem models/wakeword.bin vao phan vung "model" (partitions.csv)
Import("env")
env.Append(FLASH_EXTRA_IMAGES=[("0x310000", env.subst("$PROJECT_DIR/models/wakeword.bin"))])
