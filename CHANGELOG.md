# Changelog

## [0.9.1] - 2026-12-25

### Fixed

- A server that had been moved to another port stayed there once its preferred port was free
  again. The preferred port is now tried first; the remembered one only while it is taken.
  **Vendored copies must be resynced** (`sync-morf`).

## [0.9.0] - 2026-12-24

### Added

- **Automatic port allocation** (`morfbeacon/PortAllocator.h`, `listenPreferred`). A server asks
  for its preferred port and, when it is taken, gets the first free one in 8788-9199. The kernel
  arbitrates, so simultaneous starts cannot collide. 8787 is never assigned.
- `StatusServer` uses it and announces the port it really obtained.
  **Vendored copies must be resynced** (`sync-morf`).

## [0.8.1] - 2026-11-07

### Fixed

- **Incomplete connections no longer pile up.** `StatusServer` now aborts a connection that
  has not delivered its full request headers within 5 s, so a client that opens a socket and
  stays silent cannot hold a descriptor forever.
- **Arduino emitter: JSON escaping in `buildStatusJson()`.** `app`, `host`, `role`, `version`,
  `state`, `web_ui.path`, `label` and `description` were concatenated raw; a quote in any of
  them produced an invalid `/status` document. They now go through `Emitter::escape()`
  (now public), like the heartbeat datagram. The Qt side already used `QJsonObject`.
  **Vendored copies must be resynced** (`sync-morf`).

## [0.8.0] - 2026-10-15

### Added

- `IMetricsProvider::activity()` (default `{}`) and an optional `activity` callback in
  `FunctionMetricsProvider`: `/status` now carries the generic `activity/1` object when a
  service declares one. Additive: services that do not override it are unchanged.
  **Vendored copies must be resynced** (`sync-morf`) to benefit from it.

## [0.7.2] - 2026-09-27

### Fixed

- **Obsolete port tables.** `docs/fr/INTEGRATION.md` and `docs/fr/PROTOCOL.md` still
  proposed ComponentHub 8787, SiteWatch 8788, GatewayLab 8789. They now point to the
  authoritative `ports.allocations` of `morfTools/ecosystem.json` (desktop apps in
  8880-8899) and recall that 8787, the library default, stays reserved.
- **"morfDashboard (later)" section** described passive heartbeat listening as a
  future `presence.py`; it has existed for a long time (`beacon_listener.py`,
  morfMonitor's registry). Rewritten as the current state.

### Changed

- Em dashes replaced by `-` in the project's own files (no change under `include/`
  or `src/`).

## [0.7.1] - 2026-09-07

### Fixed

- **The `/status` server no longer starves the heartbeat while replying to a slow
  client.** `reply()` ended with a synchronous `while (bytesToWrite) waitForBytesWritten(2000)`
  drain that blocked the single event loop until a slow peer had absorbed a rich
  `/status` (~20 KB). On a degraded link the block lasted, and during it the beacon
  `QTimer` (same event loop) could not emit: the service silently stopped announcing
  its presence while it was in fact running, triggering false "service down" alerts
  across the parc. Replies now close **asynchronously** (`disconnectFromHost()` drains
  in the background, then `disconnected` → `deleteLater`), with a 10 s guard that
  aborts a dead client's socket so half-closed sockets never accumulate during a
  network degradation. **Vendored copies must be resynced** (`sync-morf`) and the
  consuming services rebuilt for the fix to reach them.

## [0.7.0] - 2026-08-16

### Added

- **Rôle de l'émetteur dans le parc.** Le heartbeat et `/status` portent désormais
  un champ `role` : `"host"` (machine généraliste hébergeant des services) ou
  `"device"` (équipement autonome type ESP32, capteur). `PresenceConfig` gagne le
  champ `role` (défaut `"host"`) et les constantes `kRoleHost` / `kRoleDevice`.
  Additif et rétrocompatible : une annonce sans `role` est interprétée comme
  `"host"`, le comportement historique. Ce rôle permet à un consommateur
  (morfMonitor) de distinguer la disparition simultanée de tous les services d'un
  poste (« machine hors ligne ») de l'absence d'un équipement, et à un tableau de
  bord local (morfDashboard) de définir « local » comme *ma machine + les
  équipements du parc*, sans confondre un capteur avec un autre poste.

## [0.6.1] - 2026-08-14

### Corrigé

- **Troncature des grandes réponses `/status`** dans `StatusServer`. Le serveur
  écrivait la réponse puis fermait la connexion (`disconnectFromHost`) sans drainer
  le tampon d'écriture : un `/status` riche (agrégation des capacités du parc)
  dépassant la taille du tampon socket (~20 Ko constaté) arrivait tronqué côté client.
  On attend désormais que `bytesToWrite()` retombe à zéro (via `waitForBytesWritten`,
  avec délai de garde) avant de fermer. Même classe de bug que le correctif appliqué
  au `HttpServer` du patron `morfTemplateService` ; à re-vendorer dans les services.

## [0.6.0] - 2026-08-13

### Added
- **Hardware state contract.** `IMetricsProvider` gains an optional
  `hardware()` method (default `{}`) exposed in `/status` next to `metrics`.
  It lets a service that manages a device report, in one place, whether the
  hardware is `present`, `none` (nothing expected here - a valid setup, not a
  fault) or `degraded` (expected but absent/faulty), plus a human `label` and
  optional `expected`/`present` counts. The service stays the sole authority on
  its hardware; a supervisor (morfMonitor) displays this block without ever
  inferring presence itself. Additive and backward compatible: a service that
  does not override `hardware()` emits nothing.

## [0.5.1] - 2026-07-26

### Added
- **Arduino emitter reaches parity for the `api` field.** `buildStatusJson()`
  in `arduino/morfbeacon_emitter.h` now accepts an optional pre-serialized
  `apiJson` block (same spirit as the existing `metricsJson` parameter), so an
  ESP32 can declare its business API in `/status` exactly like the Qt services
  do via `describeService()`. The heartbeat stays untouched - the API is not a
  capability, it lives only in the on-demand `/status` document, so a device
  broadcasts nothing more and remains fully usable with no receiver on the LAN.
  Backward compatible: the parameter defaults to empty, and an empty block emits
  no `api` key. Re-vendored into MeteoHub and GatewayLab.

## [0.5.0] - 2026-07-26

### Added
- **API declaration in `/status`** (`PresenceConfig::api`, `ApiEndpoint`). A
  service can now list its business-API routes -- `{method, path, summary}` each,
  under an optional `base` prefix -- completing the "announce what you do AND how
  to call it" goal. Deliberately not a full schema: an application that wants to
  describe parameters publishes an OpenAPI document and announces it as a web
  interface; the beacon does not reimplement OpenAPI.
- **Single source of truth for the announced detail** (`describeService()`, a
  header-only function). It serialises a service's web interface and API list
  from its `PresenceConfig`, and is called by BOTH the bundled `StatusServer`
  and any service serving its own `/status`. Until now the C++ services
  (morfAnalytics, morfMonitor…) hand-wrote the `web_ui` block in their own
  `/status`, drifting from the library and from each other; from now on they
  call this one function. Header-only, so no extra source to compile or vendor.
- **Extensibility contract, written into `docs/fr/PROTOCOL.md`.** The heartbeat
  is frozen and minimal; `/status` is the extensible detail document. Any future
  fact -- backups, HTTPS certificates, storage trends, inter-service dependencies
  -- is a new **optional top-level key** in `/status`, backward-compatible by
  construction (unknown keys ignored, unset keys not emitted). No coordinated
  re-vendor, and `proto` stays `morfbeacon/1`. This is what makes further
  enrichment additive rather than a protocol redesign.

### Fixed
- **`web_ui` was emitted by `/status` but absent from the protocol
  documentation.** PROTOCOL.md now documents both `web_ui` and `api`, with a full
  `/status` example.

### Notes
- The heartbeat is **unchanged**: the API list, like the web-interface detail,
  travels only over `/status`, so the periodic broadcast stays minimal.

All notable changes to the project are recorded in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and the project follows [Semantic Versioning](https://semver.org/) (the `VERSION`
file at the repository root).

## [Unreleased]

## [0.4.3] - 2026-07-23

### Modifié

- **Le protocole est documenté comme éprouvé sur un parc hétérogène.** La
  découverte distribuée fonctionne entre Windows, Linux, Raspberry Pi et ESP32
  simultanément, sans aucune configuration manuelle : les instances de
  morfMonitor se découvrent mutuellement, et les services publiés par le
  Raspberry Pi apparaissent automatiquement sur Windows comme l'inverse. Les
  implémentations indépendantes (bibliothèque Qt, émetteur Arduino, morfSync en
  C++ natif, morfDashboard en Python) interopèrent sur le même réseau. Le README
  ne décrit plus une intention mais un comportement constaté.

## [0.4.2] - 2026-07-22
### Ajouté

- **`check-protocol.py` valide aussi `proto` sur `/status`.** Le champ n'y nomme
  pas le transport (`morfbeacon/1`) mais la version du document du service
  (`morfmonitor/1`, `morfsync/1`…) ; répéter la valeur du heartbeat est signalé.

### Corrigé

- **L'émetteur ESP32 `arduino/morfbeacon_emitter.h` est enfin suivi.** Une règle
  `.gitignore` (`arduino/`, prévue pour les artefacts de build) l'avalait : il
  n'existait que sur un disque, alors que MeteoHub et GatewayLab en embarquaient
  des copies suivies. Vérifié identique à ces copies.


## [0.4.1] - 2026-07-21

### Added

- **`tools/check-protocol.py` - the executable reference for `morfbeacon/1`.**
  The protocol now has five implementations (two emitters, three listeners)
  that no shared code can unify, since each exists because of a platform or
  language boundary. What is common is a format, and a format without
  verification drifts silently.

  Run on the LAN, the tool validates the **real** datagrams of every
  implementation at once - the only vantage point from which all five are
  visible simultaneously. It listens, reports and explains; it emits nothing and
  changes nothing.

  Its most valuable check sits **between** the two documents rather than inside
  either: a service announcing the `web_ui` capability must serve a `web_ui`
  block in `/status`. Declaring one without the other yields an interface nobody
  can open - a defect that occurred twice, both times in a service that
  reimplements its own `/status`.

  `ts = 0` is accepted deliberately: an ESP32 without NTP has no clock, and 0 -
  readable as *unknown* - is honest where a 1970 date would be taken for a
  measurement.

  Verified against the live parc (six emitters, four platforms: Qt on Linux,
  ESP32 on two devices, all conformant) and against deliberately malformed
  input: wrong protocol, integer sent as string, missing field, malformed
  capability, implausible timestamp, and a service announcing `web_ui` without
  serving it.

## [0.4.0] - 2026-07-21

### Added

- **Presence emitter for embedded targets** (`arduino/morfbeacon_emitter.h`).
  Header-only, Arduino + WiFi only, no Qt and no ArduinoJson: an ESP32 announces
  itself with the same `morfbeacon/1` datagram as a Linux or Windows service, and
  is discovered by the same mechanism.

  Until now MeteoHub and GatewayLab were found by TCP probe, which assumes their
  mDNS name is known in advance - the opposite of discovery, and the reason
  static lists were still needed in `morfsystem.json`.

  `buildStatusJson()` produces the matching `/status` document, so an embedded
  device can declare `web_ui` and be linked to like any other service.

- **Why a second implementation exists.** The Qt library cannot run on an ESP32:
  the platform boundary makes this duplication unavoidable, exactly as it does
  for the C++ listener in morfMonitor and the Python one in RaspberryDashboard.
  What is shared is the **protocol**, not the code. Both emitters live in this
  repository on purpose - reading one beside the other is the only guard against
  a silent divergence of the format, and any change to the datagram must touch
  both files.

## [0.3.0] - 2026-07-21

### Added

- **`web_ui` capability - an application can declare that it exposes a web
  interface**, so a consumer can offer a link to it without knowing the
  application at all. This is the capability matching the library was designed
  for, finally exercised: a consumer looks for what a service *can do*, never
  for what it is *called*.

  The split is deliberate and follows *push presence / pull detail*:

  | Where | What |
  | --- | --- |
  | Heartbeat | the capability `web_ui` |
  | `/status` | `web_ui: { path, label, port, description }` |

  The datagram is broadcast by every service every 15 seconds, so it must stay
  short and stable; what may evolve lives behind HTTP and is fetched once. The
  heartbeat does not become a metadata catalogue.

- **New optional `PresenceConfig` fields**: `webUiPath`, `webUiLabel`,
  `webUiDescription`, `webUiPort`. Setting `webUiPath` is the whole declaration.

  The capability is **derived** from `webUiPath` rather than declared
  separately: the detail and the capability that makes it discoverable cannot
  drift apart. Declaring one without the other would produce either an
  undiscoverable interface or a link to nothing.

- `PresenceConfig::kCapabilityWebUi` - use the constant rather than the string,
  so producer and consumer cannot disagree on spelling.

### Compatibility

Purely additive. The protocol stays `morfbeacon/1`: no field is removed or
renamed, the new fields are appended to `PresenceConfig` **after** the existing
ones (positional aggregate initialisation is unaffected), and a service
declaring no interface emits exactly the datagram it emitted before. Consumers
unaware of `web_ui` ignore an unknown capability, as the `capabilities`
mechanism was designed for.

## [0.2.1] - 2026-07-20

### Changed

- Version badge in `README.md` and `README.fr.md` corrected from 0.1.0 to 0.2.0.
- Updated integration documentation to use canonical production project paths.

## [0.2.0] - 2026-07-19

### Added
- **`capabilities` field in the UDP heartbeat** (`PresenceConfig::capabilities`).
  Declares what a service *can do*, as opposed to what it *is called*.

  The `app` name is user-modifiable - morfSystem is GPL, anyone may rename an
  application. A consumer matching its peers by name stops seeing them at the
  first rename. Matching a stable capability (`advanced_analysis`,
  `notification`, `storage`…) and merely *displaying* the announced name keeps
  interoperability intact across renames.

  The field is **optional**: a service declaring no capability does not emit it,
  and consumers written before its introduction simply ignore an unknown field.
  Adding it therefore breaks no existing installation, and the protocol version
  stays `morfbeacon/1`.

### Compatibility - verified, not assumed

`capabilities` was inserted **in the middle** of the `PresenceConfig` struct,
which would break any consumer using positional aggregate initialisation. Every
consumer in the ecosystem was checked and re-tested:

| Check | Result |
|---|---|
| How the 5 consumers build `PresenceConfig` | Always default-construct + field assignment - no positional init to break |
| morfNotify rebuilt against 0.2.0 | Builds |
| morfSensor rebuilt against 0.2.0 | Builds |
| Any consumer parsing heartbeats | None - they only emit; the extra JSON field cannot break a reader |
| Vendored copies in consumer repos | Untouched; they keep working until they choose to re-sync |

Prefer **appending** new fields at the end of `PresenceConfig` in future
releases: positional initialisation happens not to be used today, but nothing
guarantees it stays that way.

## [0.1.0] - 2026-07-13

### Added
- First release of **morfBeacon**, the shared LAN-supervision library.
- **UDP heartbeat presence** (`Heartbeat`): periodic broadcast of a compact JSON
  datagram (`morfbeacon/1`) on port `45454`, sent to every active interface's
  broadcast address.
- **HTTP `/status` endpoint** (`StatusServer`): serves the app's detailed metrics
  on demand, plus a `/healthz` liveness probe.
- **Metrics extension point** (`IMetricsProvider`, plus a lambda-based
  `FunctionMetricsProvider`) and a one-object façade (`PresenceService`) for a
  ~5-line integration.
- Qt Core + Network only (no Widgets): usable in a headless service.
- `tools/fake_dashboard.py` tester (standard library) and a `morfbeacon_demo`
  example.
- Verified end-to-end on Windows and Linux x64, and integrated into ComponentHub
  and SiteWatch.
