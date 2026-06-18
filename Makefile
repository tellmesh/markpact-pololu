.PHONY: host esp32 all smoke clean package

host:
	./scripts/build-host.sh

esp32:
	./scripts/build-esp32.sh

all:
	./scripts/build-all.sh

smoke:
	./scripts/smoke-host-mock.sh

clean:
	rm -rf dist/* esp32/.pio

package:
	./scripts/build-host.sh
	zip -r markpact-pololu-tic-t249.zip README.md Makefile markpacts flows profiles host esp32 scripts docs dist
