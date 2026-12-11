# Shared FrameLab library port from production qml

This port is based on `a12b172`, the libxvc that ThorVision Desktop 1.3.2 ships.
The FrameLab shared APIs were brought over by path from the original FrameLab commit
`a25aaa8` (itself based on `79c19ec91c31e7c0c136d10dd5f40bbb06a1dbc5`) without merging
its ancestry; the device updater under `xdaqvc/update/` is the shipped `a12b172`
version and was not taken from `a25aaa8`. Library version/publication rules remain
those of the production baseline; this feature has not been pushed, tagged or published.

## Selected source provenance

| Donor | Selected behavior |
|---|---|
| `a352f72c13a877912795c6529de4ca7433dbd54e` | Shared endpoint configuration, stable camera identity and active source profile/port only |
| `14b320866ea28383656d385b55c296dbc2230617` | FrameRef decoding, MKV frame indexing and PC recording analytics sidecars |
| `eb6f0fb5613f2cbcc71d3eea85a891b227f3738c` | Real JPEG/H.265 MKV replay fixtures |
| `514cae798f97e6f3287967b7da2624bf22ebaf00` | Device-aware catalog/package selection and verified updater operations |
| `9008f424998782e3eff8d7ff43774b7b03f4f95d` | Shared capture API independent of device recording |
| `fb94bed2caab289bf4c2c4f299c0e65bce70bf58` | Stable camera identity before capture begins |
| `cb9f61f8616b7a0765e537070cf9d5607e71773e` | Updater readiness plus artifact role/kind/identity receipt binding |

No `RecordingClient`, device SSD/storage module, NVR recovery API or device recording
GUI is introduced. The common analytics formats remain compatible with device
recordings; reading these files does not introduce a device recorder dependency.

## Desktop integration surface

- `endpoint.h`: `xvc::device_host()`, `device_port()` and `device_url()` retain the
  established host/port defaults and support the existing development environment
  overrides. Server default arguments use the same endpoint; explicit endpoints
  remain explicit.
- `capture.h`: `CaptureRequest`, `CaptureReply`, `CaptureClient`,
  `capture_start_payload`, `parse_capture_state` and `parse_capture_profile` use
  shared camera endpoints. They never select NVR recording/storage endpoints.
- `Camera`: existing `start`/`stop` signatures remain. Stable identity is retained
  before source creation and passed when available. `stable_id`, `active_profile`,
  `adopt_capture_identity` and `adopt_capture_state` expose shared source ownership.
  Invalid profile/port data is rejected. Advertised remote ports are reference
  counted and excluded from new local camera allocations, including refresh overlap.
- `analytics.h`: FrameRef/JPEG/H.265 helpers, `index_mkv` and `write_segment` are
  headless helpers for PC recording sidecars; they expose no GUI or device control.
- `update/modern.h`: descriptor discovery separates API compatibility from installed
  application build version. Device-aware catalog entries remain separate from the
  legacy platform-only entries. AIO/NVR/profile/source identity and capability
  discovery fail closed for unknown combinations. `get_device_version` reads the
  application `/build_version`; `Server::api_version` remains the compatibility API.
  HTTPS/size/SHA-256 and updater readiness/receipt checks are retained. Missing build
  identity is not guessed from API version. No updater recovery controls are added.

NVR recorder-owned profile changes through `/recording/config`, SSD behavior and
CM5 hardware qualification are outside this port. An AIO shared-source test does
not establish those behaviors. No physical DIO writes are implemented by this work.

## Verification scope

The standalone private Release build and library fixtures cover production camera
parsing/port allocation, shared source metadata, real MKV/FrameRef/PC sidecars and
legacy/device-aware catalog/update parsers. Hardware/update integration tests are
explicitly excluded. The validator lambda syntax and test include paths are
adapted for standalone MSVC builds instead of relying on desktop include leakage.

These source fixtures do not qualify camera streaming, rendering, PC recording
through a running GUI, updater migration or NVR hardware. The operator controls
the first desktop test. No desktop application is launched by the library tests.
