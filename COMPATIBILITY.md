# Money Matters 0.2.56 build compatibility

The mod discovers game functions when the loader starts it. It has no list of approved game IDs. Mod Loader must first recognize the game and load native plugins. A loader that skips Money Matters never reaches the checks below.

## Checked builds

| Steam build | Dirt Town ID | Static checks | Simulated host and guest | Site Register controls |
| --- | --- | --- | --- | --- |
| 27366926 | `25c710534b58` | Passed | Passed | Passed |
| 27345207 | `3c3449b46d64` | Passed | Passed | Passed |

Both executables have eight player slots, 32-byte equipment rows, 480-byte task definitions, 160-byte task states and 228-byte control records. The main menu and shop calls moved between the two builds. The DLL uses the same discovery logic for both.

## Runtime discovery across the mod

The installer checks the required hook sites as a group before installing any. Each must fit inside one function, have the expected branch type and lead to the independently resolved function entry. The required sites must be distinct and non-overlapping. Every hook, including optional callbacks, is checked again immediately before the loader registers it. A recognized shared call must also pass the loader’s original-target check.

On each of the two available game images, the test harness moves the sections and their metadata in a temporary buffer, repeats discovery and verifies that all 63 callback locations and their targets move with the image. Separate tests change individual layouts, simulate shared calls and deliberately break signatures. The tests exercise recovery from those changes only. Future changes to native code, the loader, data formats, UI or calling conventions may require another update.

Steam player and friends interface versions come from the executable’s named imports. Unavailable or ambiguous versions leave that lookup unused. The game roster and player ID labels remain available as fallbacks. The saved task decoder and the live job loop must agree on the record width. The articulated chassis check uses the native position and facing readers to locate the up vector and validates their relationship before using it.

## Rental timer and pinned Jobs

The optional HUD callback identifies the pinned Jobs window from the game loop, the native mission and job title strings and the window function shared with the Escape card. It checks the top-right pivot and uses the next window position supplied by the game. A driver in an active rental gets one row above the Jobs overview, measured at the current UI scale. Leaving the rental returns the window to the game’s position. If the callback is unavailable, the timer uses space beside the detected overview without repositioning it. The original countdown, expiry and ledger are unchanged.

## Local rental numbers and station controls

The optional final-view callback uses Mod Loader’s HookCall chain. At startup the scanner locates the renderer’s camera reload, local matrix and fifth argument, checks their stack slots against the earlier camera save and matrix construction, and resolves the original view builder independently from both halves of its uniform copy. The loader must confirm the original destination even if another mod already redirected the call. No camera address or game build ID is configured in the mod.

While local rental tags are enabled in a contract, the callback copies the camera pose and finished matrix into a bounded history and forwards all five arguments. The UI selects the newest matching view for every tag in a frame. The matching limits are 100 ms, 4 metres, 2.7 radians of yaw and 1.55 radians of pitch relative to the stock camera. A session change invalidates the history. The selected matrix includes roll, aspect and rendered zoom even when the culling field of view is wider. A tag outside this view stays hidden. When no valid sample is available the game’s original nameplate projection handles the whole frame.

The offline bridge tests simulate a previously registered view callback, a loader refusal, changes in stack positions, two candidate calls and missing signatures. Projection tests exercise recentering, translation, camera angle wrap, wider culling fields, different aspect ratios and rejection of unrelated or stale samples. A physical tracking session is still needed to confirm alignment and frame timing in game.

The loader supplies the local player position. The render loop verifies camera fields against Dirt Town’s nameplate projection routine. Each visible tag requires a current lease, exact roster pointer, instance label and a verified position reader. Range uses three-dimensional distance before the tag’s height adjustment. The local setting `rental_tag_distance` defaults to 25 metres.

The layout scan derives the position, facing and pose methods from the game’s dispatchers. For rotating bodies it checks three matrix rows against the independent facing and position accessors. Other readers use a direct position, articulated body, mount-dependent pivot or interpolated sample. A missing or invalid tilt reading does not prevent drawing a verified position. The rescue calculation still requires a valid up vector to judge overturns. The startup log and offline check report position and attachment coverage separately.

Attachment lookup matches the forward carrier read and the reverse list of carried equipment in the native machine report. An unverified pointer is never interpreted as a loose tool. The station shows the carrier’s rental number or verifies its spawn owner against a purchase in the ledger. Changing drivers does not transfer ownership.

The ticket groups mounted tools by the current native carrier instance and keeps the original hire ID for all actions. The host checks live tool membership and a null carrier when accepting a ground action and again immediately before removal. If that check fails after the journal write, a Returned record with the part key and movement revision restores the former instance and cancels replacement. Earlier unkeyed acknowledgements still replay. Stored tools have no active instance. Their Spawn request only creates a loose delivery at the station.

The host identifies the native send-back group and the branch that releases a tool from a carrier outside that group. A tool return passes only the tool slot to send-back and refuses a group containing another live object. No driver is ejected for a tool move. Unknown removal signatures disable new orders that require this operation. A blocked return holds up replacement of that lease while unrelated rentals continue.

HirePart serials supply independent tool numbers. ToolDespawn and ToolRespawn identify the rental, part and current deployment revision. Before delivery the host retires the exact former instance. ToolPlaced and ToolFailed settle the request. A restart can resume a pending delivery using its deterministic instance name. No extra charge, timer or purchase is recorded. The initial Placed record still supplies the fitted setup. A new map clears physical deployments and retains each unexpired hire and its options.

Guest F2 uses the same rule controls as the host with input disabled. The guest clock advances from the host timestamp. Expiry changes the countdown only. Forward funds has no countdown. The local number preference remains editable.

The Forward Station has two Respawn paths. The mod verifies the shared delivery button and the site-copy button against the Despawn renderer and translation calls. If those controls change, the visibility hooks can fail separately from the order and reset checks. The host independently rejects Rental Respawn requests while rescue fees are active.

## Rental integration

### Attachment paint

The renderer can use a default material without looking up a named paint area. Money Matters checks the native palette and item stores, the named lookup, the default RGB slots and the calls from the bucket and data-driven model renderers. It checks the current rental, model and instance on each body selection. The material override runs only for a tool whose palette matches the current selection on that render thread. Selecting the next body clears the override. A missing material signature leaves the remaining paint paths available. Bucket profiles also supply the native `bucket` area when the shop lists no paint areas.

The loader log for the two checked images should contain `Rental attachment paint = named 1, bucket passes 2/2, model passes 3/3`. The simulated host and guest tests use empty bucket paint pages and a gray fallback and exercise the material callbacks. For a visual check in game, despawn and spawn both an included digging bucket and a separate planing bucket. Check them on the ground and on a personal excavator. Both tools should keep their issuing colors while the excavator keeps its personal paint.

### Station and delivery

The same verified catalog child supplies the available width, height and origin for the rental company bar, scrolling picture grid and two funding columns. The split follows the current UI scale, font and frame heights. The fixed headings share their right edges with the values in the four-row scrolling list. Journal replay rebuilds one row per Steam ID. Deposits increase Gains, and rental rescues add a negative fee to Losses. The two columns accumulate independently. Only Gains counts toward the existing deposit limit. Early recoveries use the incident driver and timeouts use the driver on the penalty. Equipment prices, personal penalties and simulation ticks never enter the list. Both the client and host check the current ledger balance before a donation. Journal replay preserves older donations and signed rescue balances. Only the list beneath the Pool Contributors heading scrolls. SHOP retains its full native grid.

The hauler option is probed independently. The scan checks the purchase branch for the hauler, the native Tailgate and No tailgate labels, and the popup selection write. The regular order and the fitting request must agree on the vehicle array, capability method and state method. The host addresses the matching rental instance, requests a change when necessary and verifies the result before delivery. Failure returns that rental to the ticket for retry. The original clock and price rules apply. If the probes disagree, the selector is unavailable, unverified custom fits are rejected, and ordinary purchases keep using the original game code. The log reports the result under Hauler tailgate.

A normal Despawn records the host simulation tick and remaining time together. The host checkpoints the clock and expires the rental even with no machine on the map. Old Despawn records without a clock remain paused. The host commits the recovery approval, rental return and pool debit in one record. An expired rescue uses a separate pooled penalty. Previously recorded personal charges retain their original payer.

The two personal vehicle passes in the Forward Station use the operator’s SHOP ledger. The sale catalog has a separate eligibility check. Four native searches for live equipment share a candidate predicate. Each search skips rental instances before choosing a vehicle, so a purchased copy of the same model stays eligible. The mod locates the six calls by their surrounding instructions and checks shared targets, the machine array and spawn state. A missing or inconsistent match disables rental integration. No machine is hidden by changing the simulation roster or native profile.

The host validates the lease number, instance, occupancy and rescue state before accepting Respawn or Despawn. These two new journal events save the remaining simulation ticks. The host retires the exact old machine and tool before any new delivery. Retries with an earlier instance name cannot recall a later deployment. Despawn keeps paid attachment options. Respawn also keeps the chosen tool and tiltrotator setting. Back up the contract before upgrading. Older versions cannot replay these two new events.

The rental ticket opens Dirt Town’s own **Delivery Settings** popup. The mod finds its renderer from the station board and verifies its translation, palette, type sizes, option controls, order button and output layout. It reads the folded edge width from the board’s ticket calculation. The log reports `Rental Delivery Settings = verified` on a match. If discovery fails, the ticket disables renting and spawning. Existing rental timers, inventory and the personal station can continue.

The popup receives temporary rows for the selected copy. Its confirmation writes to a private order result. A successful confirmation sends a rental dispatch request to the host. The mod never passes the player’s personal order or tool selection to the rental popup. The popup closes if another operator claims the same copy.

The rental catalog verifies the native tool compatibility check against two independent calls from the station's machine selection function. The host finds the native fit check and equip action through the station's Equip command. Both deliveries are identified by exact class and unique dispatch name. On the following simulation tick the host passes the two recorded slots directly to the game. The tiltrotator uses the native excavator arm toggle and state reader before fitting the tool.

An unavailable fitting signature prevents new loader and excavator orders. An unavailable tiltrotator signature disables that option independently. The other rentals, timer processing and normal SHOP remain available. Look for `Rental tools = verified, tiltrotator = verified` at startup.

The same journal format stores the selected tool in Dispatch and its separate instance in Placed. A rented tiltrotator is recorded as an optional suffix on the tool choice. The host rejects a request for a bare loader or excavator, an incompatible tool, or an extra that belongs to a different copy. Existing journal entries can replay. Live Windows testing is still needed to check the actual physics coupling and rendering.

The catalog child must reference the native `magnets` label and call the same child function independently identified in the Site Register. Only an active Rental pass reserves vertical space for the company row. SHOP receives its original child name and dimensions. The tests exercise four temporary providers, paging in a narrow grid, mouse release, offer filtering, and the grid's bottom edge on entry and exit.

The `rentalCompanies` directory in `src/rentals.hpp` maps stable company IDs to captions, ticket names, footers, paint colors, machines and compatible extras. The lease supplies the issuing company for each rental piece. The paint callback validates the current address and instance name. Exact tool and vehicle records take priority over group membership, so mounting a rental attachment on a different machine preserves both colors. The renderer caches a separate immutable palette for each model and color so simultaneous rentals from different fleets can use the same model. The three adaptive fleets use the unrounded ratio of the positive automatic SHOP quote to the host limit. The boundaries are 35% and 66%. Require live compatibility for mod tools. A banded hire records the issuing company ID alongside its term, so replay does not depend on the current limit. A loose tool order records the company and tool. Its first successful ToolPlaced starts the clock. A failed delivery leaves it at the station for pickup. The native board commits a tab change after rendering the previous company's quotes. No tab index is stored in the journal or sent to another player.

The mod locates the SHOP hit test, fill, caption, order ticket, separator and footer inside the native station function. The page flag, category, selected string and other panel flag are read from the game's actual tab and selection instructions. Independent references must agree. The mod temporarily supplies those fields during Rental, with a private game-allocated selection, and restores the SHOP selection after the board pass. The native grid uses filtered price quotes. Its ordinary purchase control is clipped and buying through the personal account is blocked during that pass.

The order ticket is a child of the existing board. No dedicated rental window or input lock survives a dropped draw. The test harness opens Rental from the main board and each of the three native shop pages, checks the orange selection, and exits via SHOP or the other main tabs. It simulates an interrupted draw and an operator joining. It also removes individual GUI signatures to verify safe fallback.

New rental names follow `<model>_9<five-digit contract><seven-digit dispatch>`. A numeric suffix preserves the class derived from the name. For example, `hauler_9218370000037` has class `hauler`. Older names still resolve against their ledger entry. No edits to DirtTownGauges are required for new deliveries.

The rescue probes verify the diagnostic speed and wheel contact format strings and their associated field loads. New wheelspin warnings require verified tread speed and wheel contact readings. Missing contact telemetry resets the three-second check and prevents an automatic wheelspin charge. Moving 3 m can still clear an existing warning. The incident saves the reference position, initial contact count and grace deadline for hosts and guests.

The Rental button, instance labels, duplicate check and read-only equipment paint are optional call sites. Each is discovered and checked against its native context. The rental page also requires the game's station delivery, owner assignment, machine directory, group membership, simulation tick conversion, paint area list, dismount and removal paths. A missing match disables rentals and leaves the rest of Money Matters available. Check the mod loader log for `Ironhorn rentals = verified` before playing a saved rental contract on another build.

Discovery covers the two executable images above and relocation tests. The renderer still depends on the native tree and string ABI, paint area records, stock equipment IDs and simulation semantics. A change to any of those requires another inspection. The game can also change its station layout. The rental sheet uses a separate selection state so the game cannot authorize a contract purchase, change personal paint or silently add personal equipment to the lease.

The host reads four gameplay settings and five company colors through the loader. Each color uses the company ID followed by `_color`. On a matching-version armed State reply a custom palette adds a suffix to the mode key. Its 15 channels each occupy six digits at 0.00001 precision. A missing suffix uses the defaults. A malformed suffix invalidates the reply before the guest applies it. The mode challenge, journal and packet sizes stay unchanged. The status field carries the rental term in seconds, opening limit in dollars, restriction duration in seconds and adaptive limit in dollars. The fifth distinct player with a deposit or rental rescue enables a vertical scrollbar independent of the equipment grid. New leases record their duration in seconds and enabled restrictions record the lock term. Replaying old records retains the previous three-hour rental term and recognizes the original 24-hour rule tag. Keep all peers on the same release.

The host handles all rental writes and rechecks the crew size, pool balance and item at processing time. The 240-byte journal format and handshake size remain unchanged. All peers need the new version to interpret the additional events. The native bridge test substitutes instrumented C++ callbacks for machine creation, dismount, removal and rendering. Run the rental tests alongside the previous suites.

## Quick attachment changes

The resolver finds the game’s attachment wheel by its diagnostic strings and checks three separate reads of the captured world. It follows the two branches that lead to that builder from the game loop’s input routines. The wheel selection must point to the expected equipment checks. The host receiver must pass the same slot field as the roster and transfer code to the switch handler. No key binding, vehicle ID or absolute instruction location selects these actions.

Look for `attachment wheel 1` in the offline checker and `I'm Attached = wheel, selection and host request verified` in the loader log. A missing or inconsistent signature leaves native attachment controls available. Money Matters reports that the feature is unavailable and skips the restriction. The other verified features can still run.

The first verified host state contains the current rule while the guest loads the journal. The final journal must agree. Guests with no response from the host keep the native controls. With the rule enabled, the host also refuses a pending quick switch from a guest. The physical attachment lock and shop remain separate.

For a live check, bring two compatible attachments to a spare contract. Check the wheel on the host and guest before enabling the rule. Confirm the rule, retry both controls on both PCs and verify that picking up and releasing a physical attachment still works. Test a late join and a different, ordinary game. These Windows and multiplayer checks remain outstanding.

## Flooded engines

The engine check uses the native fields independently verified against Dirt Town's respawn hint and telemetry. It runs even when the chassis orientation cannot be read. An unavailable angle cannot trigger a rollover. A missing engine reading cannot prove a flood or a recovery. Both causes use the same saved rescue entry, driver, deadline and charge. No new native calls or network messages are required.

The tests cover an upright vehicle, missing chassis and engine readings, guest handoff, a driver leaving the cab, both orders of overlapping faults, both weight bands, manual recovery, a restart and a single fee at expiry.

## Job payouts

The host scans all active peer slots before counting distinct compatible operator IDs. This includes the host and accounts whose Join entry is already queued. The same roster supplies both previews and the final Earn entries. Changes to the crew trigger State updates even if no ledger rows changed. The player count and its revision fit in the existing 272-byte header. Guests ignore older count revisions and use the existing Hello exchange to refresh on opening the job list. An open list continues receiving updates.

The host reads the increases in the game's job and sales counters separately. A job increment earns each player the funded amount divided by the crew size plus 10%, rounded to cents. If the game reports several completions in a single increment, rounding applies to the combined amount. Material sales already reflect the game's division and have no bonus. Existing ledger credits replay unchanged.

The optional currency hook changes only the amount in the task row shared by Escape and pinned jobs. Discovery checks the list, renderer, reward field and formatter together. The Escape hint has a separate check that compares the text and font height calls on both branches of the Jobs panel. The mod reuses the translation, style and color of the native hint and moves the cursor by one scaled line before the game lays out the first job.

If the currency hook is unavailable, native amounts remain and the mod omits the hint. If only the hint fails verification, the per-player amounts still work. Neither affects the host's actual payouts. Look for `Job payout labels = native task descriptions` and `Job payout hint = under native Jobs hint` in the loader log.

## Contract transitions

Version 0.2.32 marks the first entry into an unfinished job when forwarding is off. The marker uses the previously unused request field of the existing 240-byte ContractMap record. Hosts and guests apply it at the same point in the ledger. The reset clears equipment access and restores starting balances while retaining receipts, spending and earnings. Replaying a transition saved before this update still applies its original cash-only behavior. Older versions cannot read a marked transition.

## Menu and startup checks

The game draws the controls on a separate layer and sizes the paper behind them using the last item. The mod finds the end of that row by verifying the native button routine, draw channel switch, ImGui context and item bounds reader. It appends **Money Matters** using the same button routine and line spacing. No game button label, count or absolute screen position determines placement.

The log entry `Money Matters launcher = native button strip` confirms the row binding. If the row cannot be verified, `Money Matters launcher = clipboard tab` identifies the smaller opener in the clipboard area. Both paths require a verified Site Register and compatible ImGui. The X only hides the sheet. Startup locally disables the checkbox without changing stored contract rules.

## Version check and guest removal

The missing-mod check runs only on a multiplayer host with a loaded, active Money Matters ledger. The player needs a live connection, Steam ID and an empty pending-record queue. These conditions allow observation to begin. No clock can trigger removal.

Discovery checks the pending-record field against the native transfer completion path. It follows the walker placement and peer reset paths to verify how a player slot maps to a walker. It compares the native simulation owner, history array, tick, row size and XYZ position reads with the game's reset, receive and insertion code. The offline check prints `record transfer 1`, `player frames 1` and `host kick 1` when available. No guest extension or additional network message is required to observe travel.

The host samples the latest accepted character or occupied vehicle frame at most ten times per second while awaiting a version. A new connection cannot use a previous occupant's last position. Each player needs a later simulation tick at least 10 meters away in the horizontal XZ plane. Vertical motion and repeated samples cannot accumulate distance. On switching actors, restarting transfer or losing reliable position data, the host discards the origin. If discovery fails, missing-mod removal stays inactive.

Before kicking, the host checks the current world, slot, Steam ID, connection, contract mode, transfer state and movement again. A valid Hello cancels the missing-mod check, including when versions differ. A missing kick action or a failed kick produces a manual notice only after verified travel. Failed removals never produce a success banner.

The simulated host tests cover long transfers, a day standing still, vertical motion, an unrelated machine, 9.999 meters, a 6 by 8 meter diagonal, switching seats, a last-moment Hello, reused slots, simultaneous guests, ordinary sessions and unavailable game functions. The UI tests check the banner's position, black background, white text, long names and automatic five-second expiry. The final game kick uses a test substitute. A live two-PC session is still needed to verify actual disconnection.

0.2.25 introduces a versioned 272-byte network header. Keep the version, Hello, VersionNotice and VersionOK fields stable across releases so differing builds can complete the exchange without decoding ledger rows. The build script checks that the release values in the manifest, DLL resource and network code agree. A normal host and an unanswered Hello leave the guest in vanilla mode.

Each notice carries the host session ID, guest join token, authenticated player ID and a challenge for that join. The guest accepts the notice only from slot zero. The host accepts the response only on the corresponding connection after sending the notice. The next network pump rechecks the live roster and calls the game's native Kick action once with the ban flag off. No player slot is taken from the request body.

Both available game images passed the check for the host's native Kick action. Its address comes from the game loop and is verified against the host flag, peer vector, player slot, Steam ID table and branch that skips the ban path. A changed branch disables automatic removal. Look for `host kick 1` in the offline check and `Version mismatch removal = verified host kick` at startup. If verification fails or the action is refused, the host gets a manual kick notification on acknowledgment.

The guest releases the modal and its mouse capture on the OK click. Acknowledgment retries continue while the connection is present. A delayed or duplicate notice cannot reopen the modal. The ledger, shop and F10 remain unavailable on the mismatched connection. This works with the existing 0.2.25 and 0.2.26 host protocol. A guest running one of those two older builds still needs the UI fix.

The network fixture exercises matching releases, an altered guest release, Escape, an actual ImGui mouse click, dropped acknowledgments, another guest, a stale connection, reused slots and a changed kick branch. It substitutes a test function for the final kick and checks the guest slot and the ban flag. The regression test keeps the guest world alive after the click, retries the acknowledgment, delivers a duplicate notice and clicks a simulated Back to menu control in the same ImGui context. The guest fix still needs a live test.

## What happens after an update

| Area | What the mod checks | Remaining dependency |
| --- | --- | --- |
| Loader and executable | API v5, callbacks, x64 image, PE directories, section permissions, profile string, section bounds and the exception directory used to locate functions | Loader 4.0.1 or later must support the installed game. The mod leaves the loader and game files unchanged. |
| SHOP and equipment | Call relationships, registry counts, classification, price fields and the two independently checked equipment row sizes | The native offer and string layouts and the supported registry prefix must still match. A different catalog count alone does not require a new DLL. |
| Map equipment | Requires both the loader and game to report a multiplayer host. Checks the host's send-back routine against the receiver, machine group, chassis, class lookup and safety checks. Compares task targets and task types across the parser, editor and rescue lookup. | If discovery fails, the loader logs `Site equipment filter = unavailable, equipment left in place`. The filter needs the game's current placement state conventions, task data and catalog identifiers. It skips unrecognized equipment. |
| Normal shop unlocks and credits | Checks both calls to the native `owned.toml` writer, the profile reader, directory lookup, ownership, receipts and payout fields. Contract worlds skip the profile writer on autosave and exit. An extra direct call to the writer blocks activation. | A rewritten profile writer or an indirect save path can require a new version. Keep separate backups of valuable game saves. |
| Multiplayer | Verifies the roster boundary, player number and disconnect fields. Two native sends must agree on the connection method and match the adjacent status and receive methods. The mod does not change the game's player limit. | The Steam interfaces, relative order of the connection methods, packet calling conventions and loader session API still have to match. |
| Jobs and maps | Compares the task counter and iteration steps. The save slot size must agree across the register, saves page and native path selector. The save decoder and destructor must agree on object size and ledger position. | Task flag semantics, the completion tick position, native menu actions, the DIGSAVEG format and site mission syntax can change. An unavailable decoder can hide unverified maps or leave progress unknown. Unverified private paths prevent contract launch. |
| Controls and rescue rules | Reads the orientation and position method slots from native vehicle dispatchers. Confirms engine fields and the controlled vehicle type in both the respawn and telemetry paths. Checks drive input sizes, seat, initial spawn, respawn and order paths. | A new machine layout may omit telemetry for that model. An unsupported recovery operation is left to the game. |
| Configure, F2 and clipboard | Checks the embedded ImGui version, frame structure, context fields and draw data. The register uses matching native controls where available. | The DLL embeds Dear ImGui 1.92.9 docking with the game's configuration. An incompatible interface requires a rebuild. Optional button and artwork helpers have local fallbacks. |
| Contracts and pricing | The mod owns the contract format, journal, pricing, task totals and network message definitions. The 240-byte record size is unchanged. Confirmed F10, rescue and attachment rules each store their own timestamp. New F10 confirmations require 0.2.20 or later. Existing receipts determine starting funds eligibility per operator and map. Update every peer to 0.2.56 for matching rules. | Modded machine metadata, mission definitions, artwork paths, and loader spawner window names can change independently of a game ID. |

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

The simulated update tests vary section names, menu button count, button stack size, profile temporary storage, network method positions, chassis method positions, controlled vehicle type, engine readings, shop and register instructions, registry row width, payout location, roster size, peer fields, task widths, control records, save slot width and saved task location. Negative tests include a conflicting network send method, a damaged menu channel marker, contradictory counts, an extra profile writer, incompatible ImGui, an unsupported call target and inconsistent save metadata. These changes affect temporary in-memory test data only.
