# Runtime model

The flow layer only calls URIs.

```text
stepper://tic-t249/axis/x/command/move-relative
```

A runtime resolver maps `stepper://tic-t249` to one of the generated artifacts:

```text
ESP32     -> HTTP /uri/call -> firmware -> I2C -> Tic T249
RPi3      -> HTTP /uri/call -> Go binary -> ticcmd -> USB -> Tic T249
Linux PC  -> HTTP /uri/call -> Go binary -> ticcmd -> USB -> Tic T249
Windows   -> HTTP /uri/call -> Go binary -> ticcmd.exe -> USB -> Tic T249
```

The common envelope remains:

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200},
  "context": {"approved": true, "dry_run": true, "environment": "mock"}
}
```

This means the same flow can be executed across platforms while keeping the transport and implementation language outside the process definition.
