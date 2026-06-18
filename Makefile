.PHONY: host esp32 esp32p4 all smoke clean package

host:
	./scripts/build-host.sh

esp32:
	./scripts/build-esp32.sh

esp32p4:
	./scripts/build-esp32p4-usb.sh

all:
	./scripts/build-all.sh

smoke:
	./scripts/smoke-host-mock.sh

clean:
	rm -rf dist/* src/firmware/esp32-i2c-http-mqtt/.pio src/firmware/esp32p4-usb-http-mqtt/build

package:
	./scripts/build-host.sh
	zip -r markpact-pololu-tic-t249-src.zip README.md Makefile markpacts flows profiles mqtt scripts docs src dist
