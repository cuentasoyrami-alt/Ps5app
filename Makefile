PS5_PAYLOAD_SDK ?= /opt/ps5-payload-sdk
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

all: eboot.elf

eboot.elf: main.cpp
	$(CXX) $(CXXFLAGS) -std=c++20 -o $@ $< $(LDFLAGS) -lSceVideoOut -lkernel

clean:
	rm -f eboot.elf
