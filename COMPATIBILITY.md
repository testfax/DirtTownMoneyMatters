# Money Matters 0.2.20 build compatibility

The mod discovers game functions when the loader starts it. It has no list of approved game IDs. Mod Loader must first recognize the game and load native plugins. A loader that skips Money Matters never reaches the checks below.

## Checked builds

| Steam build | Dirt Town ID | Static checks | Simulated host and guest | Site Register controls |
| --- | --- | --- | --- | --- |
| 27366926 | `25c710534b58` | Passed | Passed | Passed |
| 27345207 | `3c3449b46d64` | Passed | Passed | Passed |

Both executables have eight player slots, 32-byte equipment rows, 480-byte task definitions, 160-byte task states and 228-byte control records. The main menu and shop calls moved between the two builds. The DLL uses the same discovery logic for both.

## What happens after an update

| Area | What the mod checks | Remaining dependency |
| --- | --- | --- |
| Loader and executable | API v5, callbacks, x64 image, section bounds and the exception directory used to locate functions | Loader 4.0.1 or later must support the installed game. The mod leaves the loader and game files unchanged. |
| SHOP and equipment | Call relationships, registry counts, classification, price fields and the two independently checked equipment row sizes | The native offer and string layouts and the supported registry prefix must still match. A different catalog count alone does not require a new DLL. |
| Map equipment | Requires both the loader and game to report a multiplayer host. Checks the host's send-back routine against the receiver, machine group, chassis, class lookup and safety checks. Compares task targets and task types across the parser, editor and rescue lookup. | If discovery fails, the loader logs `Site equipment filter = unavailable, equipment left in place`. The filter needs the game's current placement state conventions, task data and catalog identifiers. It skips unrecognized equipment. |
| Player balances | Checks both native profile writers, the restoring reader, directory lookup, ownership, receipts and payout fields. An extra direct call to the profile writer blocks activation. | A rewritten profile writer or an indirect save path can require a new version. Keep separate backups of valuable game saves. |
| Multiplayer | Verifies the roster boundary and checks the player number and disconnect fields in the sender and receiver paths. The mod does not change the game's player limit. | The Steam interfaces, native connection method order, packet calling conventions and loader session API still have to match. |
| Jobs and maps | Compares the task counter and iteration steps. The save slot size must agree across the register, saves page and native path selector. The save decoder and destructor must agree on object size and ledger position. | Task flag semantics, the 20-byte saved task record, native menu actions, the DIGSAVEG format and site mission syntax can change. An unavailable decoder can hide unverified maps or leave progress unknown. Unverified private paths prevent contract launch. |
| Controls and rescue rules | Verifies drive input sizes and independently checks vehicle, seat, initial spawn, respawn and order paths. | A new machine layout may omit telemetry for that model. An unsupported recovery operation is left to the game. |
| Configure, F2 and clipboard | Checks the embedded ImGui version, frame structure, context fields and draw data. The register uses matching native controls where available. | The DLL embeds Dear ImGui 1.92.9 docking with the game's configuration. An incompatible interface requires a rebuild. Optional button and artwork helpers have local fallbacks. |
| Contracts and pricing | The mod owns the contract format, journal, pricing, task totals and network message definitions. The 240-byte record size is unchanged. Confirmed F10 and rescue rules store their own timestamps. New F10 confirmations require 0.2.20. Existing receipts determine starting funds eligibility per operator and map. Update every peer to 0.2.20 for matching rules. | Modded machine metadata, mission definitions, artwork paths, and loader spawner window names can change independently of a game ID. |

A failed critical startup check leaves Money Matters inactive. A missing optional helper may affect only that feature. Check `Mods/modloader.log` for the installed game ID, `Checked game`, `Local balance protection`, `Contract clipboard`, `Private contract save paths` and `shop integration ready`. If Money Matters is inactive, its save protections are inactive as well. Keep private contract saves in the clipboard workflow.

## Testing another executable

From the source folder on Linux with Python 3 and a C++20 g++ compiler, run the following read-only check. It builds a temporary tester, treats the executable as data, and does not start the game or open a player profile.

```sh
python3 tests/run.py --check --game /path/to/dirttown.exe
```

The checker exits with a nonzero status for an unrecognized essential layout. A pass means the required code patterns and field relationships were located. Review the individual feature results too. The checker cannot confirm that the installed loader will run, that other mods will chain correctly, or that an updated function still behaves the same way.

For the two fixture families above, run the regression suite with the original executables.

```sh
python3 tests/run.py --sanitize --game /path/to/current.exe --game /path/to/previous.exe
```

The full tests use catalog, vehicle and UI expectations specific to these fixtures. AddressSanitizer and UndefinedBehaviorSanitizer cover transactions and contract tests. The bridge uses simulated game, loader and network callbacks. Separate offline checks exercised the native Site Register controls. Live Windows rendering, real Steam traffic and a future game release remain unverified.

The equipment tests check host authority, named and class targets, completed tasks, mandatory removals, trailers, special equipment, detached tools, occupied seats, reused slots and personal spawns. The tests simulate the send-back call. They do not exercise in-game physics, peer replication or a live save after removal.

The simulated update tests vary the runtime function table name, shop and register instructions, registry row width, payout location, roster size, peer fields, task widths, control records, save slot width and saved task location. Negative tests include contradictory counts, an extra profile writer, incompatible ImGui, an unsupported call target and inconsistent save metadata. These changes affect temporary in-memory test data only.
