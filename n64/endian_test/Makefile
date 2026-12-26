BUILD_DIR = build
include $(N64_INST)/include/n64.mk
all: endian_test.z64
$(BUILD_DIR)/endian_test.elf: $(BUILD_DIR)/main.o
endian_test.z64: N64_ROM_TITLE = "dRally Endian"
clean:
	rm -rf $(BUILD_DIR) *.z64
.PHONY: all clean
-include $(wildcard $(BUILD_DIR)/*.d)
