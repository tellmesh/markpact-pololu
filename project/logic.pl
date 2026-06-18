% ── Project Metadata ─────────────────────────────────────
project_metadata('markpact-pololu', '0.0.0', 'python').

% ── Project Files ────────────────────────────────────────
project_file('app.doql.less', 78, 'less').
project_file('host/cmd/uritic-host/main.go', 360, 'go').
project_file('project.sh', 63, 'shell').
project_file('scripts/build-all.sh', 15, 'shell').
project_file('scripts/build-esp32.sh', 27, 'shell').
project_file('scripts/build-esp32p4-usb.sh', 16, 'shell').
project_file('scripts/build-host.sh', 32, 'shell').
project_file('scripts/ci-markpact.sh', 25, 'shell').
project_file('scripts/docker-build.sh', 5, 'shell').
project_file('scripts/docker-down.sh', 5, 'shell').
project_file('scripts/docker-smoke-http.sh', 11, 'shell').
project_file('scripts/docker-smoke-mqtt.sh', 14, 'shell').
project_file('scripts/docker-smoke-routes.sh', 5, 'shell').
project_file('scripts/docker-tic-list.sh', 5, 'shell').
project_file('scripts/docker-up.sh', 18, 'shell').
project_file('scripts/flash-esp32.sh', 6, 'shell').
project_file('scripts/generate-urisys-runtime.py', 206, 'python').
project_file('scripts/integration-test.sh', 248, 'shell').
project_file('scripts/run-linux-http-mqtt.sh', 9, 'shell').
project_file('scripts/run-rpi3-http-mqtt.sh', 9, 'shell').
project_file('scripts/run-urisys-flow.sh', 38, 'shell').
project_file('scripts/smoke-host-mock.sh', 19, 'shell').
project_file('src/host/cmd/uritic-host/main.go', 881, 'go').
project_file('src/web/app.js', 86, 'javascript').
project_file('src/web/mqtt-ws-mini.js', 86, 'javascript').
project_file('src/web/styles.css', 19, 'css').
project_file('tree.sh', 2, 'shell').

% ── Python Functions ─────────────────────────────────────
python_function('scripts/generate-urisys-runtime.py', 'load_targets', 1, 3, 4).
python_function('scripts/generate-urisys-runtime.py', 'mqtt_meta', 1, 3, 3).
python_function('scripts/generate-urisys-runtime.py', 'profile_transport', 2, 21, 5).
python_function('scripts/generate-urisys-runtime.py', 'runtime_profiles', 2, 4, 4).
python_function('scripts/generate-urisys-runtime.py', 'build_resolver', 2, 9, 10).
python_function('scripts/generate-urisys-runtime.py', 'render_header', 1, 2, 1).
python_function('scripts/generate-urisys-runtime.py', 'main', 0, 6, 12).

% ── Python Classes ───────────────────────────────────────

% ── Dependencies ─────────────────────────────────────────

% ── Makefile Targets ─────────────────────────────────────
makefile_target('host', '').
makefile_target('esp32', '').
makefile_target('esp32p4', '').
makefile_target('all', '').
makefile_target('smoke', '').
makefile_target('resolver', '').
makefile_target('resolver-check', '').
makefile_target('ci', '').
makefile_target('integration-test', '').
makefile_target('clean', '').
makefile_target('package', '').

% ── Taskfile Tasks ───────────────────────────────────────

% ── Environment Variables ────────────────────────────────
env_variable('URITIC_IMAGE_TAG', '0.1.0', 'Docker PC runtime profile').
env_variable('URITIC_HTTP_PORT', '8791', '').
env_variable('URITIC_WEB_PORT', '8080', '').
env_variable('URITIC_MQTT_PORT', '1883', '').
env_variable('URITIC_MQTT_WS_PORT', '9001', '').
env_variable('URITIC_MQTT_BASE', 'tellmesh/tic-t249', '').
env_variable('URITIC_MQTT_LEGACY_BASE', 'uritic/tic-t249', '').
env_variable('URITIC_MQTT_CLIENT_ID', 'uritic-docker-pc', '').
env_variable('TIC_SERIAL', '*(not set)*', 'Optional Pololu Tic serial number when multiple controllers are attached.').
env_variable('URITIC_USB_DEV', '/dev/bus/usb', 'device node, but /dev/bus/usb is the most reliable for libusb/ticcmd.').
env_variable('POLOLU_TIC_URL', 'https://www.pololu.com/file/0J1348/pololu-tic-1.8.1-linux-x86.tar.xz', 'POLOLU_TIC_URL=https://www.pololu.com/file/0J1349/pololu-tic-1.8.1-linux-rpi.tar.xz').
env_variable('USBIP_BUSID', '*(not set)*', 'Docker Desktop USB/IP optional profile.').

% ── TestQL Scenarios ─────────────────────────────────────
testql_scenario('generated-api-smoke.testql.toon.yaml', 'api').

% ── Semantic Facts from SUMD.md ──────────────────────────
sumd_declared_file('app.doql.less', 'doql').
sumd_declared_file('testql-scenarios/generated-api-smoke.testql.toon.yaml', 'testql').
sumd_declared_file('project/map.toon.yaml', 'analysis').
sumd_declared_file('project/logic.pl', 'analysis').
sumd_declared_file('project/calls.toon.yaml', 'analysis').
sumd_workflow('host', 'manual').
sumd_workflow_step('host', 1, './scripts/build-host.sh').
sumd_workflow('esp32', 'manual').
sumd_workflow_step('esp32', 1, './scripts/build-esp32.sh').
sumd_workflow('esp32p4', 'manual').
sumd_workflow_step('esp32p4', 1, './scripts/build-esp32p4-usb.sh').
sumd_workflow('smoke', 'manual').
sumd_workflow_step('smoke', 1, './scripts/smoke-host-mock.sh').
sumd_workflow('resolver', 'manual').
sumd_workflow_step('resolver', 1, 'python3 scripts/generate-urisys-runtime.py').
sumd_workflow('resolver-check', 'manual').
sumd_workflow_step('resolver-check', 1, 'python3 scripts/generate-urisys-runtime.py --check').
sumd_workflow('ci', 'manual').
sumd_workflow_step('ci', 1, './scripts/ci-markpact.sh').
sumd_workflow('integration-test', 'manual').
sumd_workflow_step('integration-test', 1, './scripts/integration-test.sh').
sumd_workflow('clean', 'manual').
sumd_workflow_step('clean', 1, 'rm -rf dist/* src/firmware/esp32-i2c-http-mqtt/.pio src/firmware/esp32p4-usb-http-mqtt/build').
sumd_workflow('package', 'manual').
sumd_workflow_step('package', 1, './scripts/build-host.sh').
sumd_workflow_step('package', 2, 'zip -r markpact-pololu-tic-t249-src.zip README.md Makefile markpacts flows profiles mqtt scripts docs src dist').
sumd_deploy_target('docker_compose').
sumd_deploy_compose_file('docker-compose.yml').

