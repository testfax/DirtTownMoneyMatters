# DirtTownMoneyMatters 0.2.56

Windows x64 test build for Dirt Town. Install Mod Loader 4.0.1 or later and extract the runtime ZIP into the game's Mods directory. Replace both files in the existing DirtTownMoneyMatters folder on each PC running the mod. A vanilla host needs no installation. The game executable and version.dll are unchanged.

## Changes in 0.2.56

Rented buckets now take their color from the company that issued the tool when Dirt Town draws them, including after **Despawn → Spawn**. This covers the bucket supplied with a machine, rented upgrades and loose hires from **Near Forward Station**. A tool can use the company color even when it has no paint page. The change leaves the carrier and personal paint settings alone.

Install 0.2.56 on the host and all guests. Keep your existing contract and rentals. No new hire is required.

## Changes in 0.2.55

**Pool Contributors** shows one row per player for the whole contract. **Losses** accumulates only rental rescue fees and displays them in red with a minus sign. **Gains** accumulates every deposit the player makes. The two amounts stay separate. For example, a player who contributes $9,600 and $5,000 and incurs a $10,000 rescue has **−$10,000** in Losses and **$14,600** in Gains.

The rescue appears on the original driver's row, even if a teammate confirms it. The pool pays the fee. Equipment hires only reduce the available pool balance. The fifth player adds a scrollbar. Earlier contracts rebuild these amounts from their existing records.

## Changes in 0.2.54

Each fleet uses the same color for its swatch, vehicles and rented attachments. A tool keeps its issuing company’s paint when dropped, picked up or mounted on another machine. The carrier keeps its own paint.

| Company | Color | RGB |
| --- | --- | --- |
| Ironhorn | Teal | [0.170, 0.650, 0.630] |
| Blackridge | Yellow | [0.950, 0.900, 0.180] |
| Redstone | Red | [0.910, 0.000, 0.000] |
| Gravel Creek | Gray | [0.790, 0.790, 0.770] |
| Hired Gun (reserved) | Teal | [0.170, 0.650, 0.630] |

## Changes in 0.2.53

Saved rentals use the company that issued the lease, even if the same model later moves to another fleet. Personal paint settings are unchanged.

The driver’s timer shows the number from Rented Items between the company and the countdown, for example **IRONHORN  /  #42  2:34:16**. This number remains visible with overhead tags switched off.

## Changes in 0.2.52

Install 0.2.52 on the host and all guests. The rental timer now sits in the top right above pinned Jobs. When you get out, the Jobs overview returns to its normal position. With no jobs pinned, the timer stays in the top right. The last five minutes still appear in orange.

## Changes in 0.2.51

Install 0.2.51 on the host and all guests. Under **F2 → Player Settings**, turn on **Display vehicle number above vehicle**. Rental numbers for machines and loose tools follow the rendered camera, including head translation, yaw, pitch, roll and zoom. Your distance setting still measures from the player. The camera stays local to each PC.

No changes to AutoDump, DirtTownTobii, the mod loader or the INI are needed. The startup message **Rental tag camera = final view** indicates that Money Matters registered its camera callback. **final view (chained)** means another mod had registered first. If the renderer changes, the mod can fall back to the native nameplate projection.

To check in game, park next to a rental with a detached tool, turn and lean in the cab, tilt your head and recenter. Both numbers should follow their own equipment. Facing away should hide them. Reattaching the tool should leave only the machine number.

## Changes in 0.2.50

Install 0.2.50 on the host and all guests. Back up the contract before testing. Earlier versions cannot replay the new rental records.

- The pool list scrolls after four players. Scroll over the names to see more without moving the vehicle pictures or pool controls.
- **Near Forward Station** is the first and default destination under **Attachments**. Press **Rent Attachment** to have the host deliver the tool loose with its own number and full term. The clock starts on delivery. To share a machine’s remaining time, choose a compatible ready rental by number instead. Ironhorn’s two included buckets still come with their machines. The integrated tiltrotator requires a ready excavator.
- **Ironhorn** keeps its five machines. The three new fleets offer automatically priced mod vehicles and compatible tools. Manually priced vehicles are excluded. The host assigns a fleet using the adaptive SHOP price before player count or duplicate discounts. Existing rentals stay with their original company when the limit changes.

| Company | Slogan | Share of max_allowed_pricing | At the default limit |
| --- | --- | --- | --- |
| Blackridge Construction | Built on Solid Ground. | Below 35% | Below $420,000 |
| Redstone Heavy Industries | Heavy Iron. Hard Work. | 35% to below 66% | $420,000 to below $792,000 |
| Gravel Creek Excavating | We Dig What Others Won’t. | 66% through 100% | $792,000 through $1,200,000 |
| Hired Gun Earthworks | We Finish What Others Start. | Reserved for AI workers | Selectable, empty |

## Changes in 0.2.49

Install 0.2.49 on the host and every guest.

- **Add to Pool** accepts any positive amount up to your current contract balance. The host checks your balance again before processing the donation. This does not change earlier transactions or rescue fees.
- **Rent** shows **Still needed** and the amount inside the disabled button when the pool is short. The ticket reserves a row for **Spawn**. Ironhorn’s color appears beside its name. For multiple ready copies, choose the rental number on the attachment’s **Fits** line.
- A rental loader or excavator on site with an empty mount shows **No Attachment Fitted** on the same indented line used for fitted tools. Loose tools keep their own entries and timers.

## Changes in 0.2.48

Install 0.2.48 on the host and every guest. Back up the contract before testing. Earlier versions cannot replay a hauler order that includes a tailgate choice.

- **Rental Money Pool** and **Pool Contributors** sit side by side under the rental pictures. The list shows four players at a time. Scroll the names to see more. The equipment grid and Rented Items scroll independently.
- **On the Ground** shows the original hire number, remaining time and **On site** with the tool number and name indented below. A stored tool keeps the same countdown. Detaching a bucket does not restart its rental.
- **Articulated hauler** now has **Tailgate** and **No tailgate** in the game's Delivery Settings. Tailgate starts selected for a new hire. Each rental remembers its own choice for pickup and respawn. The host verifies the fit before marking the hauler ready. The purchased hauler already has this choice in its own delivery settings.

## Changes in 0.2.47

Install 0.2.47 on the host and every guest.

- In **Rental → Rented Items**, mounted attachments appear as indented rows under the machine carrying them. Each tool keeps its original rental number and clock. Only the machine has buttons. For purchased equipment the heading shows the machine and its verified owner.
- Detach a tool to manage it separately. **On the Ground** offers **Despawn** to store the tool and **Spawn** to move it to the Forward Station. The rescue rule blocks moving a tool directly while it is in the world. **At the Station** offers only **Spawn**, which delivers the stored tool loose.
- When a player picks up a tool during another player's request, the host cancels that move. Tools whose location cannot be verified have no controls. Rental expiry still reclaims the hired tool from a purchased machine without removing the machine or its driver.

## Changes in 0.2.46

Install this version on the host and every guest. Back up the contract before testing. Earlier versions cannot read the new attachment movement records.

- Guest F2 shows the host’s three rule checkboxes, each with its remaining lock time while locked. **Forward funds** appears under **Next Job**. All four stay read-only for guests even after a timer expires. Guests can still change their own **Player Settings**.
- Rental tags now handle the excavator’s rotating body. Enable **Display vehicle number above vehicle** to show the number over rental machines and loose attachments. A mounted attachment hides its own tag.
- **Rental → Rented Items** lists each tool under its original hire. A separately rented tool has its own number. An included bucket uses the machine number with an A suffix, such as **#106-A**. The row shows **Loose**, the rental machine and its number, or the purchased machine and its owner. If ownership cannot be confirmed, only the machine name appears.
- With the rental on site, use the buttons directly beneath a tool to move that tool alone. **Despawn** returns it to the yard. **Respawn** delivers it loose at the Forward Station. Both actions work while mounted. The existing **No Rescue get expensive** rule hides and blocks **Respawn** while enabled. The tiltrotator is integrated into the excavator and has no loose item.
- All tools share their original machine’s clock. Moving a tool keeps its number, costs nothing and leaves the clock running. At expiry the host returns the hired equipment, including tools moved onto other machines. The purchased carrier and its driver stay on site.

## Changes in 0.2.45

Set the rental number range on your PC in `Dirt Town\mod_configs\DirtTownMoneyMatters.ini`. The default is 25 metres.

```ini
rental_tag_distance = 25
```

Enter a positive distance in metres, such as `40` or `12.5`. Missing or invalid values use 25 metres. Restart Dirt Town after editing the file. Open **F2 → Player Settings** and check **Display vehicle number above vehicle**. The description shows the current range. This preference is local to each player.

Every rental in a contract has a distinct number, including multiple copies of the same model. The tag matches **Rented Items** for all players. It stays with that rental through pickups, reloads and map changes. A new hire gets a new number even if an earlier copy has expired.

## Changes in 0.2.44

- Open **F2 → Player Settings** as a host or guest. Check **Display vehicle number above vehicle** to see the Rented Items number over rentals within the configured distance of your character or current machine. The setting starts off and saves locally as `vehicle_numbers`. Other players choose independently.
- A normal **Despawn** keeps using rental time. The ready row shows the remaining time and can expire without another pickup. An unused rental waits for its first delivery. A paid rescue Despawn and a move to the next map pause the clock until delivery.
- **No Rescue get expensive** hides and blocks **Respawn** in both the standard Forward Station and Rental. Disable the rule to restore it. First deliveries and Despawn remain available.
- The pool panel shows the shared amount and contributions. A rental needing rescue displays a confirmation before early removal. The $10,000 fee comes out of the rental pool, which can go below zero. The host checks the exact rental and incident again before saving the charge.

## Changes in 0.2.43

The Forward Station vehicle list follows your SHOP purchases, including purchases carried forward by the contract. A rented machine never grants a personal unlock. If you own and rent the same model, the normal board manages your personal copy. Look under **Rental → Ironhorn → Rented Items** for each hired copy and its controls.

The same wheelspin rule applies to every driven machine with valid tread speed and contact readings. Wheelspin can start a warning only while at least one wheel is off the ground for the full three seconds. Pushing into a pile with all wheels down and working a stationary bucket with full support are safe. A brief lift followed by full contact resets the check. Older pending wheelspin warnings clear after two fully grounded readings if the machine is upright and dry. Existing fees are unchanged.

## Changes in 0.2.42

At the Forward Station, select a ready rental and press **Spawn**. Dirt Town opens its normal **Delivery Settings** popup. Select a tool there and press **Spawn** in the popup to confirm. Use the X to cancel. Escape also cancels when keyboard navigation is enabled. Closing the station or losing the ready copy also cancels the selection.

The excavator includes its digging bucket and the large wheel loader includes its large bucket. The popup lists the included tool and compatible extras rented for that specific copy. Renting a tiltrotator adds **Coupler** and **Tiltrotator** under **Dipper arm**. Paint stays locked to Ironhorn’s color. Your personal delivery choices are separate.

Use **Rental → Ironhorn → Attachments** to rent extras before spawning. Each extra shows which machine it fits. If more than one is ready, select the rental number before pressing **Rent Attachment**. Extras with no game price or contract price show **No charge** and still require rental. Setting a contract price of $0 hides a separate extra. Standard buckets remain part of the machine.

The host fits the selected tool before the rental clock starts. If delivery or fitting fails, the rental returns to Ready with its time preserved. The new setup applies to future spawns. Existing equipment already on the map stays as it was.

## Changes in 0.2.40

Open **Forward Station → RENTAL → IRONHORN**. The company row stays above the scrolling catalog. The active company is orange. The row adds paging arrows when the company names need more space.

Ironhorn Earthmoving & Civil, LLC is the first available company. Each company has its own equipment, compatible extras, order ticket and **Rented Items** list. Switching companies clears the pending selection. The pool and contributions belong to the contract. Each operator can browse independently.

## Changes in 0.2.39

Choose **RENTAL** from the main Forward Station board or from inside SHOP. The selected tab turns orange. Dirt Town displays the rental catalog in its existing **MACHINES** and **ATTACHMENTS** grid. The order ticket contains the selected item, the **RENTED ITEMS** list with its own divider, and the shared pool. Scroll the ticket for additional controls. Select **SHOP** or any main board category to leave Rental. The normal station close control still works.

New rental deliveries use a single numeric suffix so Dirt Town and DirtTownGauges can identify the original equipment class. The dispatch number still identifies the exact rental independently of a personal vehicle of the same type. Older rentals retain their persistent identifiers and may lack gauges until the next dispatch. The rescue monitor can recognize their saved model.

With **No Rescue get expensive** enabled, three seconds of wheelspin without progress and with at least one wheel off the ground starts a 15-second warning. Regaining ground contact or moving three metres clears a stuck condition. The usual recovery period follows if the vehicle remains stuck. See the rescue rules below for details.

### Host settings

The mod loader reads these entries from `Dirt Town\mod_configs\DirtTownMoneyMatters.ini` at startup. Replace both the manifest and DLL when updating. Restart Dirt Town after editing the INI. In multiplayer the host supplies the values to guests.

```ini
rental_period = 3
starting_money_max = 20400
restriction_hours = 24
max_allowed_pricing = 1200000
ironhorn_color = [0.170, 0.650, 0.630]
blackridge_color = [0.950, 0.900, 0.180]
redstone_color = [0.910, 0.000, 0.000]
gravel_creek_color = [0.790, 0.790, 0.770]
hired_gun_color = [0.170, 0.650, 0.630]
```

- **rental_period** sets the number of simulation hours for a new rental. Its countdown starts at delivery. Enter a positive number, such as `0.5` for 30 minutes.
- **starting_money_max** sets the opening amount and manual starting funds limit in whole dollars. Existing balances, earnings and forwarded funds are preserved. A player's first purchase still locks host edits for that player on that map.
- **max_allowed_pricing** sets the adaptive and SHOP price ceiling in whole dollars from 1 to 10000000. The default is 1200000. The host shares the limit with guests.
- **restriction_hours** sets the real-world lock for Disable F10 spawning, No Rescue get expensive and I'm Attached. Each starts separately at confirmation. Zero allows immediate changes. Vehicle recovery countdowns keep their own durations.

Enter each company color as `[red, green, blue]` with three values from 0 to 1. The mod uses up to five decimal places. The host's colors apply to all new and existing rental vehicles, rented attachments and company swatches. Guests keep their own INI files. Hired Gun remains empty. An invalid color falls back to that company's default.

Each rental and rule keeps the term saved when it was agreed. Editing the INI only changes future terms. Invalid entries fall back individually to the defaults above.

## Vehicle Rental Contracts

Install **0.2.56 on the host and all guests**. Back up the contract before testing. Older builds cannot read a contract once it contains rental records.

**Ironhorn Earthmoving & Civil, LLC**  
*Moving mountains on schedule.*

1. In a numbered Money Matters contract, use **Rental** beside **Shop** at the Forward Station. Select **IRONHORN** and choose an articulated hauler, large wheel loader, single drum roller (compactor), excavator or crawler dozer.
2. Type a positive amount under **Rental Money Pool** and press **Add to Pool**. You can donate up to your current contract balance. Rescue fees can still leave a player or the pool in debt. **Pool Contributors** shows each player’s cumulative deposits and rental rescue fees in separate columns. Scroll over the four rows to see more players. Contributions do not grant ownership.
3. Anyone can select a picture and press **Rent** when the shared pool covers the current price. With one player the rate is 50% of the contract purchase price. Each additional player adds five percentage points. An additional copy costs 25% less while another lease for that model exists, including a copy waiting for pickup. For example, two players pay $5,500 to rent a $10,000 hauler, then $4,125 for the second hauler. A changed price requires a fresh click.
4. Under **Attachments**, leave **Near Forward Station** selected for a separate rental, or choose a ready machine by rental number to use its remaining time. For machine delivery, select the copy under **Rented Items**. Rental paint is fixed.
5. Press **Spawn**, select the attachment in **Delivery Settings** and press **Spawn** there. Time starts with successful delivery. An unsuccessful delivery leaves the rental ready to try again. Any player can drive. The countdown appears above the Jobs overview in the top right while driving. At zero the host puts the driver on foot and returns the equipment. Keep clear of dangerous terrain near expiry.
6. Have the driver get out before returning a rental. With the rescue rule off, **Respawn** brings it back with the fitted setup. **Despawn** stores a healthy machine while its rental clock runs. Select the ready copy and use **Spawn** to choose its setup again. Returning a rental with an active rescue requires confirmation and charges the pool once. A paid rescue Despawn pauses the remaining time until delivery.

The pool, contribution history, fleet and remaining time stay with the contract independently of Forward Funds. An active rental moves to the next map as a ready pickup. Its time resumes at delivery. The clock uses simulation time and stops while the host is offline. The host checkpoints once per simulation minute and on normal save and exit. After an abrupt stop, the map and contract may reflect different snapshots. A missing machine becomes available again from the rental list.

### Testing scope

The offline tests cover personal and hired copies of one model, company-specific buttons, duplicate guest requests, a host restart during respawn, supported and stranded wheelspin with all five Ironhorn model IDs, popup selections, cancellation, a concurrent dispatch, default tools, a rented breaker with tiltrotator, simulated fitting failure, company switching, overflow arrows, catalog bounds, the native station tabs and order ticket, price isolation, numeric rental names, measured wheelspin, partial wheel contact, a 3 m recovery boundary, the INI callback, a simulated roster change with an open rental window, a slow frame, a skipped render, mouse input on a replacement screen, message retries, account debt, price changes, the rental page, journal replay and a simulated occupied return. Two supplied executables were used as data for signature checks. The test harness simulates the native calls. Live Windows multiplayer, menu appearance, placement, driver behavior and in-cab gauge drawing still need an in-game check.

## Changes in 0.2.36

**No Rescue get expensive** now monitors the engine separately from the chassis. A vehicle can flood while upright or while the game has no usable chassis angle. The countdown shows **FLOODED** and the respawn and despawn prompts identify a flooded vehicle. A stopped engine alone does not count.

Flooding and tipping the same vehicle share one deadline and at most one $10,000 fee. Clear both conditions before the deadline to avoid the fee. The original driver remains responsible after leaving the seat. Entering an already flooded vehicle to help does not start a new timer.

## Changes in 0.2.35

The Escape menu shows the calculation once, under “tick a job to keep it on screen”. This line uses the same style as the original hint and shows the current player count and any funding multiplier. For example, four players with 1.00x funding see

    Payout per player = (job reward / 4 players) + 10%

Job descriptions and pinned jobs show only the estimated dollar amount beside the task. A $250,000 reward in this example displays as **$68,750**. The payout rules are unchanged.

## Changes in 0.2.34

The host counts each connected Money Matters player once, including the host. Offline operators and guests who have yet to join the contract do not count. Opening the job list requests the current count. The host sends updates as the crew changes, even while the list stays open.

At completion the host divides the funded job reward by the current player count and adds 10% to each share. Rounding happens once, to the nearest cent. The 10% also applies in solo play. A later join or departure cannot change an earned share. Material sales keep the game's original split and the contract funding multiplier without the job bonus.

## Changes in 0.2.33

Guests can spend as long as they need loading terrain or standing still. The host waits until Dirt Town reports a guest at least 10 meters horizontally from their starting position before removing them for a missing mod. Turning, falling and walking back and forth within that radius do not count. Driving counts from the position where the guest takes the seat. Entering or leaving a vehicle starts a fresh measurement.

A matching version report clears the check immediately. Guests with a different version still get the version warning and press **OK** before removal. Normal games are unaffected.

## Changes in 0.2.32

With **Forward Funds to Next Job** off, the first successful entry into a new unfinished map restores each operator's starting funds and clears their equipment unlocks. This applies to the host and all guests, including offline operators. Buy vehicles, trailers and attachments again to unlock them. Past purchases, money spent and money earned remain in the contract history.

Switching forwarding off during a job leaves current purchases and balances alone. Rejoining, reloading and replaying a completed map do not trigger a reset. Turning forwarding back on carries current funds and unlocks into later jobs. Earlier cleared items remain locked until repurchased.

Existing contracts retain purchases from earlier transitions. After a new equipment reset, use 0.2.32 or later to read that contract.

## Changes in 0.2.31

In Shop Rules, **Next Job** now groups **Forward funds** and **Objectives** above the carryover explanation. The main menu, host F2 and guest F2 use the same order.

## Changes in 0.2.30

**I'm Attached** is a new host option in **Configure → Shop Rules** and **F2 → Shop Rules**. It appears directly below **No Rescue get expensive**. It starts off. Enabling it disables the quick attachment wheel for everyone on the contract. Bring the attachments you need and use the machine’s attachment lock to pick them up and release them.

All hook sites and destinations are verified against the running game. The mod reads Steam interface versions from the game's imports and checks job data, vehicle telemetry and the attachment controls against multiple game routines. See [build compatibility](COMPATIBILITY.md) for test coverage and limits.

## Changes in 0.2.29

Active multiplayer contracts now require Money Matters. As of 0.2.33, a guest with no valid version report is kicked without a ban after moving 10 meters. A guest who reports a different version still sees the version warning and must press **OK**.

The host sees a five-second notice at the top of the screen in white text on black. Guests kicked together appear by name in one notice. If Steam has no display name, the notice identifies the guest by slot. The notice disappears automatically and leaves the mouse free.

## Changes in 0.2.28

The Shop Rules checkbox, confirmation dialog and guest guide now use **No Rescue get expensive**. The fees, timers and contract lock are unchanged.

## Changes in 0.2.27

On the guest PC, pressing **OK** immediately closes the version warning and releases the mouse. Money Matters sends the acknowledgment in the background. After the host removes the guest, Dirt Town handles its own **Removed from the game** screen and **Back to menu** button.

To test with two PCs, leave 0.2.26 on the host and install 0.2.27 on the guest. Join an active contract and press **OK** on the guest. The warning should close with that click. Once Dirt Town shows its removal screen, choose **Back to menu**. For normal play, use 0.2.56 on both PCs.

## Changes in 0.2.26

This version-only build enabled testing the mismatch prompt against 0.2.25.

## Changes in 0.2.25

- On joining an active Money Matters game, the guest and host compare their exact mod versions before exchanging the ledger. When they differ, the guest sees both versions in a modal. Pressing **OK** asks the host to kick that guest. The player can update and rejoin.
- Matching versions synchronize normally. A disabled host or a host that never replies leaves the guest in normal Dirt Town gameplay.
- Install this build on all participating PCs. The new network format starts here. Contract files and map saves are unchanged.

## Changes in 0.2.24

- Each game startup leaves the clipboard closed and **Enable Money Matters** unchecked. The last contract stays selected. Starting the game leaves its ledger and timed rules intact.
- Choose **Money Matters** at the right end of the bottom-left menu buttons. The red **X** closes the clipboard and restores the Job Ticket. Reopening in the same session retains the checkbox, draft, selections and job order.
- The button joins the native row after the game submits its controls. It moves with new buttons and changing label widths. If the row runs out of room, the button moves above it. A build with a working Site Register but an unrecognized button strip gets a compact opener in the clipboard area.
- The mod now identifies more game data at startup, including the network send method, vehicle orientation methods, control state and engine readings. The save and network formats are unchanged. See [build compatibility](COMPATIBILITY.md) for the checks and remaining requirements.

## Changes in 0.2.23

- Fixed an empty Forward Station shop when joining a vanilla host. Each guest starts with normal prices, purchases, unlocks, credits and F10 access. The guest asks the host whether Money Matters is enabled. If the host says no or never replies, normal play continues indefinitely.
- A delayed confirmation applies to the current join only. Money Matters saves the guest’s ordinary balance when the host confirms, then uses the host’s ledger. Losing contact after confirmation keeps the contract rules in effect during resynchronization.
- The fix runs on the guest. Your existing contracts, map saves, player profile and network format need no migration.

## Changes in 0.2.22

- Normal solo and hosted maps leave `*.save.DirtTownMoneyMatters` and `DirtTownMoneyMatters-*.last` absent. The host tells guests that Money Matters is off using temporary session data. Opening the shop or joining as a guest does not create a ledger.
- Opening a map with a disabled standalone ledger leaves that file untouched. An existing active legacy ledger still resumes. The mod never removes old files on its own.
- Numbered contracts continue to save their own ledger and private maps. The contract and multiplayer formats are unchanged.

## Changes in 0.2.21

- Solo players, hosts and guests keep their normal Forward Station unlocks and credits. Contract autosaves and exit saves leave the local `owned.toml` untouched. Entering a normal map loads the player's original profile. Normal purchases and unlocks save as usual.
- Contract purchases, prices and balances still use the contract ledger. Equipment removed from a multiplayer map stays confined to that map's private save.
- Install the update on each PC. Each player protects their own profile locally. Upgrading preserves the current profile and cannot recover a class that was already missing. The contract save and network formats are unchanged.

## Changes in 0.2.20

- Map equipment removal applies only in multiplayer. Solo play leaves all equipment in the loaded save alone. Switching to solo does not recreate equipment previously removed and saved in multiplayer.
- After an operator's first successful purchase of any item, the host can no longer edit that operator's **Starting Funds** on this map. Vehicles, attachments, trailers and delivered materials all count. Operators can keep shopping. Spawning equipment, forwarded unlocks, failed orders, refunded deliveries and rescue fees leave the setting alone. Prior receipts and starting amounts are preserved on upgrade.
- **Disable F10 spawning** now requires host confirmation. Enabling it starts a 24-hour real-time lock on this contract. Its timer runs independently of **No Rescue get expensive**. Both countdowns continue while the game is closed. An existing F10 setting keeps its previous state without a retroactive lock.
- **Operators** shows each player's unlocked vehicle count. Hover over the count to see the names in alphabetical order. Scroll the mouse wheel over the count for a longer list. Older unknown item IDs are listed separately from the vehicle count.
- Update the host and guests together. Versions through 0.2.19 cannot read a new F10 confirmation record.

## Changes in 0.2.19

- **Forward Station → SHOP** lists items from cheapest to most expensive within each category. Solo players, hosts and guests see the current contract prices, including host overrides and automatically priced mods. Equal prices keep their existing order.
- Items priced at $0 remain hidden. The F2 price editor, purchase history and regular Dirt Town shop with Money Matters disabled keep their existing order.

## Changes in 0.2.18

- In a multiplayer Money Matters contract, the host sends back vehicles and ordinary trailers supplied with the map. The pickup work truck, Forward Station trailer, loose attachments and special equipment such as conveyors, feeders, crushers and screeners stay. Equipment players spawn stays too.
- **In multiplayer, map-supplied dozers, excavators and articulated haulers are always marked for removal, even if a job requires them.** A job tied to a specific removed vehicle may become impossible to finish.
- Other vehicles and trailers stay while an unfinished task needs them. A named target keeps that instance. A task that accepts any machine of a class keeps one matching machine. A Find task for an entire class keeps all its targets. When the last requirement ends, the host checks again for removal.
- Occupied machines and groups Dirt Town considers unsafe to return wait until the game allows it. Changes apply to the running contract and its own map save. Original saves and map definitions stay untouched.
- **Shop Rules → Map Equipment** explains these rules to the host and guests. Install 0.2.18 on every PC. The contract and network formats are unchanged from 0.2.17.

## Changes in 0.2.17

- Hosts and solo players can switch between **Shop Prices**, **Funding** and **Shop Rules** in the same Configure or F2 window. The contract number and close button stay in place. Guests keep their read-only F2 window and can see the forwarding setting.
- **Funding → Forward Funds to Next Job** is checked by default for both new and existing contracts. The host can change it before launch or during play, including while task counts are loading. Each contract saves its own setting.
- With forwarding off, the first visit to the next unfinished map starts each operator at their configured starting funds. Changing the setting leaves the current balance alone. Rejoining, reopening a save and replaying completed maps preserve balances. In 0.2.17, unlocks carried over in both modes. Starting with 0.2.32, switching off forwarding resets unlocks on the next new job.
- **Operators** lists the owner by name without a separate HOST label. The owner retains all permissions.
- Versions before 0.2.17 cannot read a contract after its forwarding setting has been changed.

## Changes in 0.2.16

- **Shop Rules** is immediately to the right of **Funding** in Configure and in the host's F2 menu. **Back to controls** returns to the same tab.
- **Delete Contract** wraps at spaces using the active game font. The warning keeps `.mm.save` intact. Cancel, Escape and the deletion rules are unchanged.
- Startup now checks the installed game's payouts, roster, task records, profile saves and UI before enabling gameplay integration. A changed layout can be recognized when the game's own readers, writers or row counts agree. The loader log identifies the area of a failed check.
- This version keeps the existing contract file format, transaction records and network protocol. Install the new DLL and manifest on every PC. No separate compatibility component is required.

See [Build compatibility](COMPATIBILITY.md) for test coverage, the read-only build checker and remaining dependencies.

## Changes in 0.2.15

- **Contracts to choose from** only lists maps with at least one verified job task. The clipboard reads the site's mission definitions and editor changes. It can check the latest save when the site definition is unavailable. Empty or unverifiable sites stay hidden. Your existing contracts and the game's Site Register keep their original entries.
- Hosts and guests see their contract ledger balance while playing. Each player's PC keeps their regular Dirt Town balance separate during autosave and restores it on leaving. Install this version on every PC before joining. It preserves the amount at entry and cannot reconstruct an earlier balance overwritten by an older build.
- Use the red **X** to close Money Matters windows. F2 and Escape still work as before.
- **Configure** stays gray on a new draft. It becomes available when **Create Contract** successfully saves the contract. Reopening a saved contract also enables it while Money Matters is on.
- **Jobs to Complete:** lists the maps in the current contract. Original maps are locked. You can remove a later addition until you first enter that map in Solo or Multiplayer. Both minus buttons then stay disabled, even if the map is at 0% or you move to another job.
- The contract journal restores the lock on restart, including for existing 0.2.14 contracts. Selecting a map, canceling a launch or automatically skipping a copied save with 100% progress leaves it removable until you actually play it in that contract.
- **Delete Contract** sits beside **Jobs to Complete:**. Select a saved contract and enable Money Matters to use it. The confirmation identifies the contract number. **Cancel** or **Escape** leaves everything unchanged.
- Confirming **Delete Contract** permanently deletes that contract’s ledger, settings, operator history and all its private `.mm.save` files, including copies from removed maps. Original saves and other contracts remain intact. The clipboard opens a new draft.

### Editing the map list

- Open an existing contract, enable Money Matters and choose a site under **Contracts to choose from**. Select **New map** or a save, then press **+**. This adds the map at the end and saves the change immediately. Choosing an existing save creates a separate `.mm.save` copy when you press **+**. You can extend a completed contract.
- Maps present at creation are locked. On contracts created before 0.2.14, all maps already on the list count as original. Once a site is in a saved contract, its save selector is locked.
- Use **−** in either list to remove an unplayed addition. Hover over a disabled **−** to see why the map is locked.
- Removing a map updates the job numbers, total task percentage and launch selection. Other maps keep their own files and progress. The removed map’s private save stays on disk. Adding that site again uses the newly selected save or a new world. The contract keeps its settings, balances, vehicle unlocks and operator history.
- Install 0.2.56 on the host and each guest. 0.2.14 reads extended contracts but allows played maps to be removed. Versions before 0.2.14 cannot read an extended map list.

## Changes in 0.2.13

- **Create Contract** copies each selected save into the numbered contract folder. For example, `player-test.108.save` becomes `player-test.108.mm.save`. Picking or changing a file in the draft does not copy it. If any required copy fails, the draft stays open and the contract is not created.
- The first unfinished map is selected automatically. Click the row for a completed map to replay it or click the next unfinished row to switch back. Maps further ahead with unfinished tasks stay queued. Finishing all maps still allows replays. The selected row reads **LAUNCH** and the buttons include its name, for example **Solo Flower Hill** and **Multiplayer Flower Hill**.
- **Operators** beside **Configure** lists the selected contract's players, including those who left. This read-only history stays accessible with Money Matters off. The contract saves the item name and category at purchase so removing a vehicle mod does not erase its name. For older purchases the clipboard uses the local catalog when available and shows unrecognized item keys separately. The table shows each operator's vehicle count, money spent, money accrued and balance. Hover over the count to see the vehicles. Spending includes purchases, delivered supplies and rescue fees. Canceled orders are excluded. Only gameplay earnings from jobs and material sales count as accrued money. Starting balances and transfers are excluded.

### Progress and settings

- **Job %** shows completed tasks divided by all tasks on that map. **Total**, just left of the job number, adds completed tasks across the contract and divides by all tasks across those maps. Completing both tasks on a two-task map with eight tasks still open on another map gives 20%. Hover for counts. No rounding occurs until the percentage is displayed.
- The clipboard reads new sites from their mission definitions and editor rows. For existing saves it uses the game's saved task ledger. After a map has been played its verified objective count comes from the contract journal, including when another map becomes active. A map without tasks shows **N/A** and adds zero to both counts. **--** means a count is unavailable or still loading. The total waits for all counts. Launch eligibility uses the actual task counts before rounding.
- The inactive form is gray. The selector displays the map name or **New map**. The open list still shows unique filenames.
- **Enable Money Matters** is on the clipboard only. **Configure** and the host's **F2** editor identify the selected contract. The shop hint is in the lower left. Opening a world outside a contract does not give edit access.
- **Funding → Funding Multiplier** starts at **1.00x**. Drag to **5.00x** in **0.10** steps. Releasing the slider saves the value for this contract. The host applies the multiplier to the job reward before splitting it and adding 10% to each share. For material sales, the host multiplies the share already calculated by Dirt Town. Starting balances, transfers, refunds, costs and penalties do not change. The ledger records final cents so replaying a save never multiplies a payout again.
- When Money Matters is off, **Continue**, **Load** and **Host** block saves belonging to a contract. The notice identifies the contract to reopen. The original save is available through the regular menu once the contract has its private copy. Keep the mod loaded for this protection.

### Clipboard controls

- Enabling Money Matters hides the yellow Job Ticket, its buttons and the line from the selected site. Closing the clipboard or disabling Money Matters restores them. Site Register and More Options stay available in both modes.
- Configure now uses the station’s preview lookup for the grid and the selected item. The game supplies the menu renderer before any playable map has loaded. Pack images and generic illustrations remain available as fallbacks.
- Choosing a save updates the map name and filename and changes the matching entry in the draft queue. Choose **New map** to remove that save choice.
- **New contract** keeps the current Enable setting. The new contract has its own number, empty queue and fresh settings. Existing contracts retain their saved settings.

The checkbox and save choices use the Site Register’s press-and-release handling. Drag away before releasing to cancel. The animated menu background does not open a map session.

The mod looks up the menu functions in the installed executable at startup. In Mods/modloader.log, `Clipboard input = native Site Register` means the row function was verified. If a later build changes that routine, `Clipboard input = ImGui` identifies the built-in ImGui button fallback. If the register data or shared ImGui layout cannot be verified, the clipboard stays unavailable and the normal Site Register remains in place. No game addresses are pinned to a build number.

## Contract clipboard

Choose **Money Matters** in the bottom-left row of the main menu. The clipboard opens to the left of Site Register. Each time you start Dirt Town, the checkbox starts off, even for an existing contract. New drafts get a random five-digit number. The controls below the checkbox stay gray and inactive until you enable it.

Use the red **X** in the top right to close the clipboard. This returns the native Job Ticket and preserves the draft. The **Money Matters** button opens the clipboard again. A guest joining multiplayer still needs confirmation from the host before contract rules take effect.

1. Check **Enable Money Matters**. A new contract starts as a draft with **Configure** disabled.
2. In **Contracts to choose from**, the most recent save for each site is selected by default. Click the selector to pick a file or **New map**. The selector displays the site name for a saved game. **Map Save** shows the filename. You can change it after adding a site and before creating the contract. If a site has no saved game, **Map Save** reads **New Save**. Hover over a shortened filename for the full name. Scroll either list to see more rows.
3. Press **+** to put a site into **Jobs to Complete**. Use **−** in either list to remove it from the draft. Change the order by removing a site and adding it again. Each site can be on the list once.
4. **Create Contract** saves the map list. Open **Configure** to set prices, starting funds and shop rules before launch. Joined guests have read-only rules. Check the highlighted row and choose **Solo** or **Multiplayer** to start the named map. Dirt Town handles world creation, loading, hosting and its normal confirmation dialogs. After a restart, check **Enable Money Matters** to use the launch buttons.
5. Save your world and return to the main menu. After all verified objectives are complete, the next launch starts the next job. Resolve outstanding deliveries and rescues first. A previously saved contract site with no objectives still offers **Finish job** with a confirmation after at least eight seconds of empty task lists in play. This action never grants an objective payout.
6. Click the contract number to select a saved contract or start a new one. The clipboard selects the most recently modified contract by default. Use the clipboard's launch buttons to continue it. A missing save blocks the launch, so the mod cannot silently replace it with a new world.

### Files and balances

The host stores contracts under `DirtTownMoneyMatters/Contracts` in the Dirt Town profile. Back up the ledger and the entire matching folder together. For example, contract 28282 with two maps could contain the following files.

- `contract_28282.DirtTownMoneyMatters` holds the ordered maps, settings, progress and player accounts.
- `contract_28282/1/player-test.108.mm.save` holds a private copy of the selected world.
- `contract_28282/2/flower_hill.mm.save` holds the second world. For a new map, save the world before leaving it.

Older contracts retain their journals. The first time you launch each old map, the mod copies its linked save into the contract folder. Keep the source available until then. The mod never intentionally launches an original save for contract play. If the game functions for private paths cannot be verified, the clipboard refuses to launch.

By default, balances, unlocks and shop settings follow the crew across a contract. Revisiting a completed map preserves the other maps’ progress and restores that map’s starting funds restrictions. The same ledger applies to every map in the contract. No separate transfer is required. Numbered contracts keep their funds and unlocks separate from legacy standalone maps. Use 0.2.56 on the host and all guests.

### Verification

Editing tests cover both minus buttons, original map locks, adding to completed contracts, removing a skipped map ahead of a partially finished job, first entry locks, canceled launches, saved copies, conflicting writes, restart and guest replay.

The deletion tests cover Cancel, Escape, confirmation, recent gameplay writes, changing the selected contract, sharing the same source save between two contracts, removing earlier copies, rejecting links and preserving unrelated files.

The offline suite checks register discovery on builds 27366926 (25c710534b58) and 27345207 (3c3449b46d64). It simulates 60 background steps before the register opens and varies the number of simulation steps between menu frames. At 2560 × 1440 and 125% scaling it checks that the same button stays under a stationary pointer for 3,000 frames, 30 clicks toggle exactly 30 times, and a 240-frame hold toggles only upon release. Other checks cover dragging away, clicking the label, popups, Configure, four launch choices, saved settings, a pending launch and an outstanding contract write on return from a map.

The menu tests exercise the native row with extra controls, different label widths, an overflowing row, a missing row hook, repeated opening and red X clicks. They also simulate a separate graphics device for the start screen, missing texture frames, a pack preview, both versions of the ticket and the connector arrow. Mouse clicks change the file for an already queued map and select a new contract with the switch on and off. Storage tests cover rollback when a source is missing, moving the original after creation, reopening an older contract and replaying a finished map while another is at 3 of 8 tasks. The Operators popup is checked at five resolutions and after disabling Money Matters. The history test restarts the contract with no guest or shop catalog and checks names, unlocks, balances, spending and income against the committed purchases and payouts.

These tests run offline. Live Windows rendering, audio and Steam hosting remain unverified. A successful menu setup reports `Configure pictures = shop previews` and `Job Ticket = linked to Enable Money Matters`. If the required calls change in a future build, the affected feature falls back to illustrations or the game's own ticket. In Mods/modloader.log, a new session should report `Map session ready` only after a playable map starts.

## Changes in 0.1.17

Fixed the disabled (Enable Off) SHOP path on game build 27366926 (25c710534b58): the native category lookup faults at +0x12e1f81 when a priced item has no station registry record. Both native shop category callsites now use the verified category mapping and reject a missing item, even with the system off. The disabled shop draws a private snapshot of the native offers, filtering unregistered rows only. Original prices, purchases, ownership, balances and the map's disabled status remain native; no mod-priced offers or ledger changes are introduced. Offers reappear once their registry records are available.

## Changes in 0.1.16

Shop Prices, Funding, Shop Rules, Player Funds and Purchased Items now use the gold paper gradient from the Escape menu. Entry fields, checkboxes, item cards and tooltips use the same palette. The recovery dialogs keep their dark background.

## Changes in 0.1.15

The **Funding → New players** explanation now wraps at word boundaries. Funding and Shop Rules keep **Steam ID** together on one line.

## Changes in 0.1.14

The host’s **F2 → Funding** tab replaces **Starting Funds**. Forwarding starts enabled. Only the host can change it for a saved contract.

## Contract settings

The host and guests should all use 0.2.56. Older versions cannot read a new multiplier record. Previous contracts default to 1.00x until the host changes the value. The contract number in the header identifies the settings being edited. Configure opens only for a saved contract and writes changes directly to its own journal. The game validates the filename and number inside the file before writing.

Use **Enable Money Matters** on the clipboard to leave or resume Money Matters. Leaving during any active rule lock keeps the selected contract's rules active when it is resumed. You can use another contract or launch an unrelated map in the meantime.

## Host controls

- Open **F2 → Shop Rules** as the host to set **Disable F10 spawning**, **No Rescue get expensive** and **I'm Attached**. Guests see the saved rules when they press F2.
- A player's first successful purchase locks their starting funds on the current map. Money Matters remembers this by Steam ID across reconnects and restarts. Each new map starts with its own record. A forwarded item is not a new purchase.
- The Funding panel replaces the editor with **Starting funds locked** after the first receipt. Earnings, further purchases and forwarding still work. A material order counts once delivery succeeds.
- Install 0.2.56 on every computer. The saved history reconstructs starting funds even for operators who are offline.

## I'm Attached

Open a saved contract as host, select **Shop Rules** and check **I'm Attached**. Confirm to start a separate lock for the configured period. Cancel or Escape leaves the checkbox off. The timer uses the host’s real-world clock, continues while the game is closed and follows the contract across maps. The checkbox unlocks when the timer ends. The rule stays on until the host unchecks it.

The restriction covers solo play, the multiplayer host and every guest, including players who join later. F2 shows guests the rule and its countdown. The host also rejects quick changes sent by guests while the rule is active. The physical coupler, loose attachments and the Forward Station remain available. Other contracts and ordinary Dirt Town sessions are unaffected.

Install 0.2.56 on each PC. If a game update prevents the mod from verifying all the attachment controls, Shop Rules reports the feature as unavailable. A saved setting retains its timer. Check the loader log before relying on the restriction on a new game build.

## No Rescue get expensive

Open **F2 → Shop Rules** as the host. The rule starts off for a new contract. Checking **No Rescue get expensive** opens a warning. Choose **Enable rescue fees** to confirm. **Cancel** or Escape returns to Shop Rules without enabling the rule. F2 closes the menu without confirming.

Confirming **No Rescue get expensive** locks Money Matters and rescue fees for the configured period on this contract only (24 real-world hours by default). The host saves the time in the contract journal. The countdown continues while the game is closed.

When the countdown ends, **You can turn this off now** appears and the checkbox becomes editable. Rescue fees remain on until the host unchecks the box. Enabling the rule again starts a new lock. Other settings remain editable throughout.

When enabled, any of the three conditions below can start a rescue for a driver. Getting into an already overturned or flooded personal vehicle does not start a timer. The host also checks unattended rentals for tipping and flooding. The host and guests see minutes and seconds at the top of the screen. The driver's own countdown appears first.

| Vehicle weight | Time to recover |
|---|---|
| Up to and including 200,000 kg | 15 minutes |
| Over 200,000 kg | 30 minutes |

| Cause | When the countdown starts | How to recover |
|---|---|---|
| Tipped | The chassis reaches 90° from upright, or stays at 75° or more for at least 0.75 seconds. | Bring it back to within 60° of upright. |
| Flooded | Dirt Town reports the engine flooded state used for its respawn hint. A switched-off engine alone has no effect. | Clear the flooded state. |
| Stuck | Treads or wheels spin at 0.5 m/s or more for 3 seconds with a driver seated, brakes released, at least one wheel off the ground throughout and less than 35 cm of horizontal progress. The first 15 seconds are a warning. | Regain wheel contact for two consecutive samples or move at least 3 m horizontally. Full support also clears older warnings after two samples. |

The tilt and movement thresholds are mod settings in the code. The game supplies the chassis orientation, controls, position, tread speed, wheel contact flags and engine state. Full ground contact resets the three-second test even if the wheels are slipping. Parking, braking and pivoting in place are excluded. Getting out or releasing the throttle alone does not clear a stuck timer. An incident can have several simultaneous causes, with only one debit.

The host uses the vehicle mass available to the pricing system. It uses the model estimate if a weight is missing. The mod checks vehicles four times a second when enabled. Tilting and motion checks require a recognized chassis and a valid orientation. For personal equipment the engine check needs a verified driver and a change from a dry engine to a flooded one. If the engine reading disappears, that alone cannot trigger a charge or clear a reported flood. It uses the vehicle's vertical axis and leaves a small margin for rocking at the edge of a rollover. Network reports go through the shop connection. The host checks the driver, machine and current condition and saves the result. An unverified observation cannot trigger a charge.

Recover the vehicle before the deadline to cancel the timer. If the host verifies the vehicle still needs help at expiry, the original driver pays **$10,000 once** for personal vehicles. For a rental the pool pays the same fee, including when the pool has insufficient funds. Leaving the seat, handing off the vehicle or disconnecting does not move that charge to somebody else. Balances can go below zero and job earnings pay down the debt. A new incident requires recovery first. Disabling the rule cancels pending timers.

### Early recovery

On supported builds the mod checks the selected vehicle before Dirt Town draws the in-cab respawn prompt. A matching rescue replaces the original prompt and button. Ordinary resets, on-foot actions and game-over dialogs keep their usual behavior. While the rule is active the station offers Despawn and blocks Respawn. The in-cab recovery prompt remains available.

Check for `In-cab dialog replacement: enabled` in `Mods/modloader.log`. On the driver's PC, look for `RESPAWN_DIALOG` in `DirtTownMoneyMatters.log` with `result=replaced`, then `result=confirmed` or `result=canceled`. If the game changes the dialog code and the mod cannot verify the call, the loader log reports `unavailable` and the original dialog remains.

For a personal vehicle only the original driver can approve an early recovery fee. Other players can help recover it manually. Any operator can approve a rental Despawn from Rented Items. The dialog shows the resulting pool balance. Actions on other vehicles are unaffected. The rule is independent of the F10 setting.

The host validates the sender, session, incident number and machine, then saves a single $10,000 debit. The mod releases the requested game action only after that debit is on the ledger. The same incident cannot charge a second fee on expiry. If the game refuses the action after payment, retry it while the incident is still marked paid. A connection failure can interrupt the action after payment. Reconnect and check the balance before retrying. A map change or a different vehicle cancels the pending action. A saved payment survives restart. The mod never repeats an old reset automatically after a restart.

The host saves absolute deadlines with the map. Time away counts toward the deadline. On reload the host checks the vehicle again before charging. A machine absent from the roster for ten seconds is cleared without a fee. In the mod log, look for `RESCUE_WATCH`, `RECOVERY_PROMPT`, `RECOVERY_REQUEST_TX`, `RECOVERY_REQUEST_RX`, `RECOVERY_SETTLED`, `RESCUE_REPORT_TX`, `RESCUE_REPORT_RX`, `RESCUE_START`, `RESCUE_CLEARED` and `RESCUE_CHARGE`. A charge is a separate ledger event and does not add an equipment purchase.

## Pricing and balances

- **starting_money_max** ($20,400 by default) is the starting amount for a new account and the maximum starting amount the host can enter. Earnings and previously earned balances brought forward can exceed the manual limit. Existing map balances and purchases are preserved.
- By default, a numbered contract keeps balances across maps. Legacy standalone map forwarding requires a verified set of objectives.
- Shop Rules wraps text at spaces and shows the current forwarding status.
- Five stock items have new default prices. Other stock items keep their normal prices. Only modded vehicles receive automatic prices, using both dimensions and weight.
- **Save price** keeps the host's choice on that map, including $0. **Use automatic price** returns a modded vehicle to automatic pricing. The price panel identifies the source of the current price.

## Controls and multiplayer

- Guests press **F2** for a read-only **Shop Rules** page. Hosts open **F2 → Shop Rules** for the same information, including current map settings, personal funds and the objective count.
- New operators start with the configured amount. Existing operators keep their balances by default. The host can set up to the configured limit per player before their first purchase on that map.
- Shop prices, funds, purchases, the F10 setting and objective progress are sent over the game connection. Each computer keeps a timestamped event log beside the DLL.
- Automatic pricing is limited to modded vehicles. The host can still edit any available item, including stock vehicles.
- Open **F2 → Shop Rules** and hover over the F10 confirmation count to check each connected guest. Use 0.2.56 on the host and all guests for matching prices and rules.
- Escape returns from Player Settings. On the main F2 page, F2, Escape and the Close button release this mod’s mouse and input focus. If the loader tries to open its spawner while blocked, the mod hides it and asks its Close button to release the loader’s own mouse hold.

## Changes in 0.1.5

Use **F2 → Shop Rules → Disable F10 spawning** to block Mod Loader’s spawner for everyone on the current map. Choose **Disable F10** to confirm the restriction. Cancel or Escape leaves the setting unchanged. Closing the host menu keeps the rule in effect.

Setting a price to **$0** removes that item from sale. The editor uses the station’s button renderer where available, with an outlined fallback. Prices and starting amounts follow the Windows regional settings on each computer.

Click in a number to place the blinking caret at that digit. A teal outline marks the active field even between blinks. Use Ctrl+A to replace the whole amount, then press Enter or click Save. The price, starting funds and both search boxes use a dark, scale-aware caret. The mod restores the game's cursor settings after each input.

## Changes in 0.1.4

The native station category lookup on build 25c710534b58 can read address 0x18 if an offer is absent from the station registry. The crash log identifies the lookup and its caller, without the offending ID. The plugin now stores its own item and description text for the draw, checks IDs twice and supplies the category from that same list for both the grid and details. If registration is missing or changes, the item stays out of SHOP until the station lists it. Look for `SHOP skipped` in the loader log. Existing ledger records remain compatible.

The F2 menu keeps the station controls and uses the Escape menu’s paper colors. The same colors appear on the balance panel and purchase history. The interface uses the game's fonts through the loader.

### Pictures

Both Configure and F2 use the same item ID. The game gets the first opportunity to draw each item. If it produces an empty thumbnail, the mod checks the item's pack and corresponding Mods folder for matching JPG, JPEG and PNG files. It checks the item ID in common subfolders, the filename stem from that item's mod.toml entry and then preview, thumbnail, cover or icon at the pack root. Pack covers may depict more than one item. The game decodes loose images and retains ownership of the textures. Extra lookup is optional when the image functions change in a new game build.

The fallback illustrations are drawn by the DLL. They represent equipment types and may differ from the exact model. The loader log identifies the first source used per mod item with `Artwork` and reports changes. A game preview, a pack image and an equipment illustration are distinguished. Browse the Mods tab to load every card. Restart the game after installing new image files.

## Installation

1. Close Dirt Town on the host and guests. Install the same version of [Dirt Town Mod Loader](https://github.com/veilednet/DirtTownModLoader/releases) on each PC, version 4.0.1 or later.
2. On every PC, extract the runtime ZIP into the game's `Mods` folder. The resulting files are `Mods/DirtTownMoneyMatters/mod.toml` and `Mods/DirtTownMoneyMatters/DirtTownMoneyMatters.dll`.
3. Launch the game and load a map. Look for `shop integration ready` in `Mods/modloader.log`, then a map session entry showing the player's role and number of shop offers. The mod uses API v5. It needs no extended Luau or F10 spawner. Leave your companion and version.dll in place.
4. Test on a spare map before using a long-running save. Keep the host and guests on the same build and catalog. Guests without the plugin cannot use the synchronized shop.

## Host controls

As host, press **F2** during a contract to open or close the controls. Switch directly between **Shop Prices**, **Funding** and **Shop Rules** using the tabs beneath the contract number. A solo player is the host. You can open it anywhere on the map. If the shop data or save path is still loading, a status panel opens first and switches to the editor automatically.

For an update, replace both files in the existing mod folder on every PC. The new version reads earlier ledgers. Map and objective records require at least 0.1.6. Keep a copy of an older save and its matching ledger if you plan to downgrade. Version 0.2.56 uses the `host controls` setting. The loader adds it with the F2 default even if it previously wrote `host menu = Ctrl+F1` in the INI. The old line is ignored.

The log should show `Host controls binding = F2`, `shop integration ready`, and `Map session ready. host, slot 0`. An earlier version could stop at `check 60` when the loader was sharing a shop lookup. This build verifies the original function through Mod Loader and preserves the earlier callback. If the loader cannot verify a hook, F2 shows a startup notice and the original shop stays active.

- **Disable F10 spawning** applies to the host, solo players and all guests running this build. The host saves the rule and sends it to guests with the map ledger.
- **Shop prices** opens on **Vehicles**. Use the category buttons for **All**, **Vehicles**, **Attachments**, **Trailers**, **Materials** and **Mods**. **Other** appears for uncategorized entries. Select a picture to edit its price. The search box matches names and item IDs within the current category.
- **Mods** groups added items across categories. Items also appear under their regular category with a MOD badge. The game supplies the thumbnails first. Hover over a picture or the selected title to see the item ID.
- **Save price** records the current value on this map. **Use automatic price** restores size and weight pricing for a modded vehicle. **Restore default** returns a listed stock item to the table below. **Restore game default** returns other items to game pricing. The header explains the $0 rule. Entering zero changes the button to **Remove from SHOP**. Saving **$0** hides the item from SHOP and rejects new purchases, including stale quotes. F2 still lists it as **Off sale**. Existing buyers keep their unlocks and purchase history.
- **Funding** lists the players on this map. Select a player and save an amount up to the configured limit before they make their first purchase on this map.
- Grouping updates as you type. Use the local decimal separator and up to two decimal places. For example, the same price can appear as `1,100,000.50` or `1.100.000,50`. The maximum shop price follows the host’s **max_allowed_pricing** setting, which defaults to $1,200,000. The maximum account balance is $1,000,000,000. The ledger uses cents. The game's shop can round its native display.
- The host credits each connected account its share of new job rewards and material sales. Your regular Dirt Town balance stays separate. Map unlocks stay separate from global ownership. Paint services and unrelated mod spawners are outside this item shop.

## Player balances

A numbered contract keeps your funds and purchases in its own ledger. Returning operators resume at their contract balance. If the host switches forwarding off, each new unfinished map starts with the configured funds and no purchased equipment unlocks. The game displays each confirmed balance after synchronization. Your PC keeps your ordinary balance locally and restores it on exit. The mod does not send your ordinary balance to the host or other players. If the game build’s profile saves cannot be verified, Money Matters remains inactive.

### Normal shop and equipment unlocks

Dirt Town stores the classes you have driven or hitched together with your credits in `owned.toml`. During a contract the mod skips both writes to that file, including a final write after a guest disconnects. It leaves an absent profile file absent. No backup or replacement file needs to be copied back on exit. The next normal map reads the original unlocks. The contract's price overrides, sorting and hidden items apply only to its own shop. Normal play uses the game's catalog, purchase rules and prices.

To check a session, look in `Mods/DirtTownMoneyMatters/DirtTownMoneyMatters.log` on the affected PC. `LOCAL_PROFILE_PRESERVED` records a skipped profile save. `NATIVE_SHOP` lists the item IDs offered when the regular shop first opens with a populated catalog. An equipment class can be unlocked for spawning without appearing for sale in the native catalog.

### Earlier standalone maps

Older versions created a `.save.DirtTownMoneyMatters` ledger beside each regular map. The `DirtTownMoneyMatters-<hostSteamID>.last` file contains a path to an older standalone ledger. Neither file is required for numbered contracts.

A normal game with no standalone ledger or a disabled one uses the regular Dirt Town shop. It never imports funds from the last standalone job. A standalone ledger that was already active can still resume its previous balances, purchases and rules. In that case the host can still update the legacy pointer.

To set aside standalone test data, close Dirt Town and move the corresponding ledger and pointer to a backup folder outside the game profile. Leave the original `.save` files, `owned.toml`, the numbered contract ledgers and their entire folders in place. If you later want the old standalone history, restore the ledger beside its matching save with the game closed.

## Multiplayer and live event log

Each join starts with regular Dirt Town gameplay, regardless of the guest’s clipboard setting. The guest sends a Hello to the host. Only a valid reply from the host for that join can activate Money Matters. While awaiting confirmation, F2 shows **MONEY MATTERS OFF** and the normal shop remains usable. After confirmation, contract purchases wait for the ledger to finish loading. A new join starts fresh.

On the guest, look for `using the native shop unless the host confirms Money Matters` in `Mods/modloader.log`. A compatible host can then produce `host confirmed Money Matters` or `host confirmed normal play`. A vanilla host can leave the first line unanswered for the entire session.

Open `Mods/DirtTownMoneyMatters/DirtTownMoneyMatters.log` on the host. The mod appends each event and flushes it as it happens. It includes map and account activity, price changes, purchases, deliveries, refunds, earnings, objective totals, legacy forwarding, local balance restoration and guest confirmations. The file contains Steam IDs, display names and balances. Redact private information before sharing. The sidecar holds the recovery data. Deleting a log while the game is closed does not erase purchases.

The mod uses the game's existing reliable multiplayer connection with its own message prefix. It needs no Autopilot installation. The host decides the price and approves the purchase against the saved balance. A stale quote is refused. Every synchronized guest gets the same map prices and purchase list. The station hides a zero-price item while preserving prior purchases.

To check a specific price or purchase, find the **PRICE** or **PURCHASE** revision on the host. A **SYNC_TX** line shows the guest slot, Steam ID and revision range submitted. On the same map and connection, **SYNC_ACK** with an `applied_through` number at least as high confirms that guest reported applying the revision. Rejoining clients request missing entries. For F10, check the separate frame-level confirmation below.

Both examined game builds expose eight Steam slots including the host. The mod does not raise the game's own player limit. Its sync logic supports additional slots when the game exposes a compatible, verifiable larger table. The offline tests exercise eight and sixteen players, including a dropped price message, a purchase by every guest and removal from sale.

### Version check

In an active Money Matters game, a mismatch opens a message after the guest loads. It shows the host's version and the guest's version. The host withholds the contract ledger and the guest cannot buy anything through the Forward Station. The guest's usual balance stays intact. Waiting, pressing Escape or opening F2 cannot confirm the dialog. The guest must press **OK** before the host requests a kick. No ban is applied.

The host log records the two releases under `VERSION_HELLO`. The guest logs `VERSION_MISMATCH` when the notice arrives and `VERSION_OK_CLICK` when the player dismisses it. Check the host log for `VERSION_OK` with `kick=sent` and then `DISCONNECTED` for the same slot. The host checks the current connection and Steam identity again before using Dirt Town's Kick action. If the action is unavailable, the host receives a prompt to kick that slot manually.

### Guests without Money Matters

Guests without the plugin and builds predating 0.2.25 cannot report a version or show the warning. A disabled plugin or a failed load can also leave a guest silent. The host checks the version report from each connection. It cannot inspect the files on the guest's PC.

In an active multiplayer contract, `WAIT_FOR_PLAYER` means the host has finished transferring map records and is waiting for native player updates. `WAIT_FOR_MOD` means the host has a starting position. A valid version report ends the check for that connection. A gap in later messages cannot cause a missing-mod kick. Reconnecting starts a new check. Solo games, ordinary hosts and guests waiting for a host reply perform no removals.

After 10 meters of horizontal displacement without a report, look for `MISSING_MOD` with `kick=sent`, followed by `DISCONNECTED`. Kicks within half a second share a banner. A later group gets its own five seconds. If transfer or player movement cannot be verified, the guest stays connected. If the movement threshold is met and the kick routine is unavailable or refuses the kick, the host gets a request for manual removal.

### Check the contract mode in the log

The host log shows **SYSTEM_TX** when a saved change is sent and **SYSTEM_ACK** when the corresponding guest reports the matching revision and mode after a frame. The acknowledgment includes the guest slot and Steam ID. **SYSTEM_APPLIED** records local mode changes. A send alone does not demonstrate the guest has applied the setting. This is cooperative reporting and requires a compatible mod on the guest.

## F10 spawning

The host can uncheck the rule after its countdown reaches zero. It stays on until the host unchecks it. Confirming it again starts a new lock. While any timed rule is locked, leaving the clipboard keeps the contract armed. Other contracts remain independent.

While Money Matters is armed, the checkbox blocks the entire Mod Loader spawner panel, including machines, attachments, trailers and its other actions. The shop trailer, purchased items and normal use of spawned equipment stay available. A remapped spawner key opens the same panel and follows the same rule. Other mods' spawning tools are outside this setting.

The loader draws its spawner window after the mod frame callback in 4.0.1. After the host confirms Money Matters, the mod suppresses that window while loading the contract rules and while the host blocks it. The mod uses the loader’s Close control to drop a separate spawner mouse hold. It leaves the system keyboard, other mods and the loader configuration alone. A future change to the loader's window or control IDs may require an update.

### Verify a guest

1. On the host, check **Disable F10 spawning** and confirm. Once saved, the guest count refreshes. Hover over it for the player names and slots. A guest that has not confirmed the current revision shows as **Unconfirmed**. The count does not include the host.
2. In the host’s `DirtTownMoneyMatters.log` or `Mods/modloader.log`, find **F10 TX** for the guest slot and the latest revision. This records submission to the game transport. A guest needs Money Matters to establish a session and receive the map journal.
3. The guest log records **F10 RX** after the synchronized rule runs in its frame callback. The host logs **F10 ACK** only after a matching guest report returns. Match slot, revision and state across logs. Each guest repeats the receipt on its regular sync while the rule is active. The live indicator expires after eight seconds without a fresh confirmation, or on disconnect or a change of rule.

This is cooperative client reporting. The log cannot prove another computer is running unmodified code. A guest without the plugin has no local restriction. Older clients cannot send the new acknowledgment. For a gameplay test, try the spawner on the guest with F2 closed and confirm that ordinary camera movement resumes.

## Stock defaults

| Equipment | Game ID | Default price |
| --- | --- | ---: |
| Crawler Dozer | `dozer` | $12,000 |
| Large Wheel Loader | `large_loader` | $8,000 |
| Articulated Hauler | `hauler` | $10,000 |
| Excavator | `excavator` | $20,000 |
| Tipper Body | `tipper` | $5,000 |

Only verified stock entries receive these defaults. The Tipper Body is an attachment. Other stock equipment retains the game's price or its normal availability. A saved host price has priority over every default.

## Automatic prices

Only modded vehicles are eligible. The host reads the dimensions from the vehicle file or measures the model's bounding box. It reads the configured mass from the vehicle or its component bodies. Missing measurements use estimates by equipment type. The host calculates prices in the background and shares them with guests.

| Length × width × height | Mass | Automatic price with the default limit when both inputs match |
| ---: | ---: | ---: |
| 40 m³ | 5 metric tons | $90,000 |
| 120 m³ | 20 metric tons | $150,000 |
| 300 m³ | 45 metric tons | $270,000 |
| 700 m³ | 100 metric tons | $650,000 |
| 900 m³ | 135 metric tons | $800,000 |
| 1,000 m³ | 180 metric tons | $1,000,000 |
| 1,500 m³ | 250 metric tons | $1,100,000 |
| 3,500 m³ | 350 metric tons | $1,200,000 |

With the default limit, each measurement is interpolated between its own scale points. The price uses the geometric mean of the two amounts, each capped at $1 million. An additional amount applies only when the vehicle weighs at least 180,000 kg and its bounding box measures at least 1,000 m³. That amount is the geometric mean of the surpluses above $1 million. Prices round to $1,000 within the $90,000 to $1,200,000 range. Below either threshold, the maximum is $999,000.

For a custom limit, the host scales the portion of the curve above $90,000 to the new maximum before rounding. A limit at or below $90,000 sets every automatic price to that limit.

On load, the mod recalculates prices recorded as automatic. A host override within the shop limit stays fixed until changed, even if the host entered the same number as the automatic price. Version 0.1.6 recorded clicks on **Use automatic price** like a manual edit. To recalculate one of those prices, click **Use automatic price** once in 0.1.16.

Version 0.1.5 saved automatic and manual prices in the same format. Initial prices written before the first player joined are identifiable as automatic, so this version ignores them for ineligible equipment and recalculates them for modded vehicles. Later unmarked prices are preserved to protect manual edits. If an older price remains, select the item and choose **Restore game default** or **Use automatic price**. No ledger deletion is required.

## What appears in the list

The host menu combines the current map’s station registry and shop prices. It checks for late registrations every 1.5 seconds and refreshes when opening the host menu or drawing the board. Items are identified by ID, so duplicate labels stay distinct and a saved price survives a change in display name. Equipment mods must register an item with the game. Disabled mods, standalone scripts and equipment exclusive to a separate spawner have no station entry. The forward station itself cannot be ordered.

The loader log reports the category counts, number of mod items and available offers. Unavailable items are hidden from F2, category counts, search results and SHOP. If the equipment becomes available later, it appears with its saved or automatic price. Past purchases remain in Purchased Items. Share the same game version and equipment mods with every player.

## In the trailer

**Player Funds** appears in the upper right of the forward station board. It lists balances for players recorded on this map, including returning players. The minus button folds the panel. **Purchased Items** lists successful purchases with local time, player, item, price and a **Current** or **Forwarded** label. Use the search box to filter by player or item. Hover over a buyer for the numeric identifier.

Buy using the station's normal shop, which groups vehicles and trailers under Machines. The shop receives a temporary list with the map prices while drawing. The underlying game price list stays intact. The host checks identity from the connection, the quote, balance and previous purchases. A machine or attachment becomes available to the buyer on the board and carries over to a new job when forwarding is enabled. Another player can buy their own copy. The game still handles driving, seating and use of spawned machines. Native limits on delivery space, machines already in use and valid attachment combinations still apply.

Materials are single deliveries. A refused delivery returns the reserved funds. Wait for the purchase to be saved before leaving. The text on some native shop panels can still describe the original account or cross-map system.

## Persistence and recovery

For a numbered contract, back up both the `contract_#####.DirtTownMoneyMatters` file and its matching directory on the host. For an active standalone legacy game, keep its existing ledger together with its original map. Steam Cloud support for these files has not been established.

Confirmed changes are flushed to the active ledger independently of Dirt Town autosave. A short final record is discarded on reopening. A corrupted full record or write failure pauses purchases. Keep the original ledger intact if a fault is reported. A ledger contains account numbers, display names, the spawner rule, prices and transactions. Treat it as private save data.

There is no atomic commit across the game save and the ledger. After a crash, the world can roll back to its previous autosave while the ledger keeps later purchases. A machine unlock remains on the buyer's board. If the crash interrupted a material delivery, open **Funding**, select the player marked with an exclamation mark, check what is in the world and choose **Delivered** or **Refund**. The mod avoids automatically sending a second delivery. If a completed delivery disappeared in a world rollback, the host can compensate by adjusting that player's starting funds.

## Build support and tests

The manifest allows any game ID. The plugin checks the loader version, API, game functions, field relationships and call targets at startup. It relies on the loader starting the plugin and supplying the required events. A failed startup check leaves the original shop in effect. Check the log after a game update. A future game or loader update can require a compatibility change.

The offline checks simulate Mod Loader 4.0.1 and 4.0.5 with API v5 and two game images, `25c710534b58` and `3c3449b46d64`. The checks cover menu controls, save routines, shop pictures, recovery actions and the in-cab dialog. The tests read all 34 stock entries from each mapped file, exclude the forward station and simulate all 13 vehicle IDs reported by the station in the affected session, late registrations, mismatched entries, removal while opening SHOP, native and extra image paths, plus purchases. Tests cover F2 with a saved legacy shortcut, host access, read-only guest rules, delayed map data, an earlier callback and rejection of mismatched targets. An older December 10 image was rejected. This plugin leaves the companion, loader, Steam installation and game executable unchanged. Tests simulate the game’s autosave and exit routines using different host and guest balances.

Version tests cover a real ImGui OK click, delayed confirmation, different releases, a second guest, slot reuse, duplicate acknowledgments and rejoining with the correct release. The native kick call is simulated. Guest tests cover 100 unanswered requests, late confirmation, a reply from another guest, stale join tokens, lost contact after confirmation and balance restoration. Mode tests cover 15 simulated guests, a late join, host-only edits, native shop callbacks, leaving a rescue-locked contract, old saves, and retained accounts. Pricing checks cover the $1,200,000 limit, both decimal separators, stale multiplayer quotes, previous higher prices, old receipts and purchases after an upgrade. The tests also simulate starting funds restrictions, guest reports, an exit before a report arrives, the 200,000 kg boundary, multiple drivers, coupled equipment, 16 simultaneous rescue incidents and a single debit after a restart. The test suite renders five screen sizes including 1600 × 1000. It exercises account and price changes, duplicate and stale transactions, guest requests, a late join, eight accounts, a changed player slot, separate maps, delivery errors, all 239 possible incomplete record lengths, invalid checksums and conflicting writes. It draws the menu with Dear ImGui and simulates clicks. The bridge tests use game files as read-only data and replace the live native game and network calls with fixtures. Steam transport, native item artwork, physical spawning, driver handoff, control focus, Windows storage and restart behavior still need a gameplay test.

The rule tests cover opening and canceling the warning, F2 and Escape, loss of the map, guest synchronization, restarts, older saves, renewal and the exact unlock time using a simulated host clock. They also check the displayed countdown at 24:00:00, 23:59:59 and 00:00:01, followed by the unlocked message.

The recovery tests send real ImGui mouse clicks to both confirmation buttons, Cancel and the fee checkbox. Simulated game calls cover both station and cab actions, a pending timer, loss of the target, ownership changes and input release. The multiplayer test checks slot 8, repeated or stale packets, the wrong driver, a concurrent timeout, a free recovery and a restarted host. It uses mock connections and native game calls. The game executables are inspected as data.

For a live flooding check, enable the rule and drive a healthy vehicle into deep water without rolling over. Check that Dirt Town reports a flooded engine and both players see the same countdown. Exit the seat, recover the vehicle and check both balances. Repeat with a rollover during the flood and verify that only one timer runs. Check the early respawn fee on a separate incident.

For a live rescue check, use the same DLL on both machines and arm Money Matters on the host. Stay in the tipped vehicle and open the normal respawn menu. Verify that only the dark warning appears and that the button is disabled. Cancel the warning on the guest and check the balance on both screens. Then repeat, check the box and accept the fee. Verify one `RESCUE_CHARGE` on the host and the same balance on both screens. Check that an unrelated vehicle still works normally.

For a live rescue check, try a guest driving another player's vehicle. Confirm both screens show the same timer after the guest exits. Recover one vehicle in time and leave another tipped through expiry. Check both balances after rejoining and confirm only one charge. Check Funding before purchase, after purchase and after a successful vehicle spawn.

For a live shop check, use one host and one guest. Turn the F10 rule on with the guest's spawner open. Confirm that it closes, then try F10 on both computers with the host menu closed. When the lock expires, turn the rule off, check that the panel can open, then re-enable the rule before reloading the map. Open F2 as the guest and compare Shop Rules with the host’s page. Set different balances, buy the same machine as each player in turn and try having the other player drive it before buying it. Check that only the first buyer can order it until the second purchase. Test a supply order, reconnect, then reopen the same save and another map. Confirm the ledger stays with the intended save. Verify forwarding on a test contract with three jobs. Earn funds on the first map and check both balances on the second. Turn forwarding off, then enter the third map and verify both configured starting amounts. Replaying the first map should preserve the current balances and equipment.

## Build from source

Use Python 3.10+ and LLVM-MinGW with its x64 Clang and windres wrappers. The packaged build used LLVM-MinGW 20261202 UCRT. From this folder run `python build.py --bin /path/to/llvm-mingw/bin`, or use `python build.py` with the tools on PATH. The build folder receives the DLL and runtime ZIP. No game content is bundled.

For Linux tests with g++ run `python3 tests/run.py`. Add `--sanitize` for address and undefined behavior checks on the transaction suite. Append `--game /path/to/dirttown.exe` for each game build to check its mapped data and the integration fixtures. The included SDK v5 header and Dear ImGui 1.92.9 docking sources have notices under licenses. License text is also embedded in the Windows resources.
