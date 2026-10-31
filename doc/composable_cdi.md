# Composable CDI — runtime feature visibility

A node whose CDI is assembled at boot from a base segment plus whichever
optional segments the stored feature flags call for. The configuration tool
only sees the sections that apply to how the board is actually set up.

First implemented on `applications/nucleo_io`, target
`freertos.armv7m.st-stm32f303re-nucleo-dev-board`. Tested on hardware.

---

## 1. Why

The Nucleo IO board can present the same eight physical outputs on port D
either as eight independent consumers or as two mutually exclusive groups of
four, and can carry between zero and eight MCP23017 expanders. Declaring all
of it statically means the user scrolls past three or four sections that do
not apply to their board, and has no indication which ones are live.

Three feature flags in NVS now decide what the CDI contains:

| Flag | Values | Controls |
|---|---|---|
| `portd_exclusive` | Independent / Exclusive groups of 4 | which Port D segment is shown |
| `porte_exclusive` | Independent / Exclusive groups of 4 | which Port E segment is shown |
| `num_mcpios` | 0, 2, 4, 6, 8 | how many 32-line MCP segments are shown |

The flags are read at boot, before the CDI is registered. Changing one takes
effect on the next reboot.

---

## 2. How it works

### The memory space

`src/openlcb/CompositeCdiMemorySpace.hxx` is a read-only `MemorySpace` that
serves several `const char[]` fragments as one contiguous stream. Fragments
are added with an enable flag; disabled ones are skipped. Nothing is copied
into RAM — the fragments stay in flash and reads are satisfied by
`memcpy` from the right one.

```cpp
auto *space = new openlcb::CompositeCdiMemorySpace();
space->add_piece(openlcb::CDI_DATA, openlcb::CDI_SIZE - 8, true);
space->add_piece(openlcb::CDI_EXT_PORTD_EXCL_DATA,
    openlcb::CDI_EXT_PORTD_EXCL_SIZE - 1, feat_portd_exclusive != 0);
space->add_piece("</cdi>\n", 7, true);
stack.set_cdi_space(space);
```

**The byte counts are not arbitrary.** `GroupConfigRenderer` emits
`"</%s>\n"`, so `CDI_DATA` ends with `</cdi>\n\0` — eight bytes. Strip all
eight and re-append the closing tag, or the extension segments land *after*
the root element closes and the XML is malformed. `- 1` on the extension
fragments strips only their NUL.

`SimpleStackBase::set_cdi_space()` stores the pointer; it is consumed in
`default_start_node()` when `loop_executor()` runs, so it can be called any
time before that.

### Generating the fragments

`etc/prog.mk` detects `cdi_ext_config.hxx` in the target directory and adds
`-DHAVE_CDI_EXTENSIONS` to the `compile_cdi` host build.
`src/openlcb/CompileCdiMain.cxx` then calls `render_cdi_extensions()`, which
the app supplies. For each optional segment it emits:

| Symbol | Contents |
|---|---|
| `<NAME>_DATA[]` | rendered XML as a raw string |
| `<NAME>_SIZE` | `sizeof` of the above |
| `<NAME>_ORIGIN` | NVS origin |
| `<NAME>_EVENT_OFFSETS[]` | config-space offset of every Event ID, zero terminated |

### Event IDs — the part that is easy to miss

`factory_reset_all_events()` assigns each event a unique ID by walking
`cdi_event_offsets_ptr`, which points at `CDI_EVENT_OFFSETS`.
`CompileCdiMain.cxx` generates that array from `ConfigDef` — and `ConfigDef`
contains only the base segment. Extension segments are separate top-level
segments it never walks, so **their event slots are never initialized and all
read back identical.**

The app concatenates the base array with each extension's and installs the
result through `SimpleStackBase::set_event_offsets()` before the version
check. That API exists for exactly this case.

Build the list **unconditionally**, not from the feature flags. The NVS layout
is fixed, so an extension's slots exist whether its segment is visible or not;
assigning them up front means they are already unique if the feature is
enabled later, and it avoids a circular dependency with the flag read.

---

## 3. appl_main ordering

The order is load-bearing. Each step depends on the one before.

```
1. set_event_offsets()        base + all extension event offsets
2. read feature flags         seed CDI defaults first if version mismatched
3. assemble CDI               set_cdi_space()
4. hardware init
5. MCP23017 init              only the installed chips
6. Port D consumers           one variant, per flag
7. Port E consumers           one variant, per flag
8. MCP MultiConfiguredPC      one 32-line instance per installed pair
9. check_version_and_factory_reset()
   then init_extension_defaults() if a reset happened
10. CAN / serial transports
```

**Why the factory reset is last.** `ConfigUpdateFlow::factory_reset()` walks
its listener lists synchronously. Handlers built in steps 6-8 register
themselves in their constructors, so running the reset before them means
their `factory_reset()` hooks never fire and the extension segments keep
whatever was in NVS. Deferring is safe because those constructors read no
configuration — they only register — and the `apply_configuration()` pass is
driven by `do_initial_load()`, which cannot run until the executor loops.

**Why the flags are seeded in step 2.** The flags decide which handlers exist,
so they must be valid before step 6, but a `CANONICAL_VERSION` bump means the
flag bytes still hold data from the previous layout. On a mismatch, step 2
writes just those three bytes with their CDI `Default()` via
`CDI_FACTORY_RESET`, and the step 9 reset rewrites the same values. Both
sides read the default from the CDI declaration, so they cannot drift.

**Why `init_extension_defaults()` runs after step 9 rather than from a
listener hook.** Two reasons. Only one variant of each port has a handler
built on any given boot, so the hidden variant's hook would never run and
switching modes later would surface its leftovers. And the active variant's
hook *blanks* the same descriptions this function pre-fills — running after
`check_version_and_factory_reset()` returns is unconditionally after every
hook, rather than depending on where `FactoryResetHelper` happens to sit in
`pendingListeners_`.

---

## 4. NVS layout

Origins are **derived**, never hardcoded — each extension starts where the
previous one ends:

```cpp
static constexpr unsigned PORTD_EXCL_ORIGIN =
    PORTD_INDIV_ORIGIN + PortDIndividualExtension::size();
```

A segment's own base comes from `group_opts().get_segment_offset()`.
`ConfigReference::offset()` is a **non-static** member, so
`IoBoardSegment::offset()` does not compile; only `size()` is static.

Current layout:

| Segment | Origin | Size |
|---|---|---|
| base `IoBoardSegment` | 128 | 1055 |
| Port D independent | 1183 | 192 |
| Port D exclusive | 1375 | 128 |
| Port E independent | 1503 | 192 |
| Port E exclusive | 1695 | 128 |
| MCP pair 1 | 1823 | 1248 |
| MCP pair 2 | 3071 | 1248 |
| MCP pair 3 | 4319 | 1248 |
| MCP pair 4 | 5567 | 1248 |

`CONFIG_SPACE_END` = **6815**. Event offsets total **372** (68 base + 16 + 8 +
16 + 8 + 64×4), with the last event ending exactly at 6815.

Both variants of a port keep separate NVS regions, so switching modes leaves
the other mode's configuration intact.

`CANONICAL_VERSION` is currently `0x1212`. Bump it whenever any offset moves
or stored values must be re-initialized. Because the origins chain, changing
the base segment shifts everything after it.

---

## 5. Porting checklist

### Travels unchanged

`CompositeCdiMemorySpace.hxx`, `set_cdi_space()`, `set_event_offsets()`, the
`prog.mk` detection, the `CompileCdiMain.cxx` hook, and the split-header
config pattern. All pure C++ or build system, no MCU dependency. The
generator runs on the build host. Because origins are derived, a board with
different line counts recomputes its layout automatically.

### Must be checked per target

**Config space has to fit the storage.** For EEPROM emulation:

```
CONFIG_SPACE_END  ≤  eeprom file_size  ≤  SECTOR_SIZE / 2
EEPROMEMU_FLASH_SIZE  ≥  2 × SECTOR_SIZE     and  % SECTOR_SIZE == 0
```

`SECTOR_SIZE` and the eeprom `file_size` come from the board's `HwInit.cxx`;
`EEPROMEMU_FLASH_SIZE` from `__eeprom_start`/`__eeprom_end` in
`memory_map.ld`.

| Board | file_size | SECTOR_SIZE | Cap | 6815 fits |
|---|---|---|---|---|
| `st-stm32f303re-nucleo-dev-board` | 8192 | 16384 | 8192 | yes — exactly at the cap |
| `st-stm32l451ce-ctc` | 8192 | 16384 | 8192 | yes, already matches |
| `st-stm32l432kc-nucleo` | 512 | 2048 | 1024 | **no** — needs 16384 + 32K reserved |

**`static_assert(CONFIG_FILE_SIZE <= 7500)` in `main.cxx` is board-specific.**
It is a hand-set margin under the F303's 8192, not a universal limit.
Retune it.

**STM32L4 specifics.** `STM32L431xx` / `STM32L451xx` are already in the L4
branch of `Stm32EEPROMEmulation.cxx` with `PAGE_SIZE 0x800`, `BLOCK_SIZE 8`,
`BYTES_PER_BLOCK 4`. The different block geometry works out to the same
capacity as the F3 (`16384/8 × 4 == 16384/4 × 2 == 8192`), so the file_size
math is unchanged. `HASSERT(SECTOR_SIZE == PAGE_SIZE)` applies only to the
**F7** branch — the L4 path does multi-page erase, so a 16384 sector over 2K
pages is fine.

**`SHADOW_IN_RAM`.** The weak default is `false`. A board that sets it `true`
heap-allocates the eeprom `file_size` — 8192 bytes, which is 12.5% of an
L431's 64K. `st-stm32l432kc-nucleo` sets it true, but with a 512-byte file.

**File-backed config.** A board using SPIFFS or SD rather than EEPROM
emulation should call `create_config_file_if_needed()` instead of
`check_version_and_factory_reset()`, and the two must agree on who detects
that a reset happened. Step 2 treats a failed open as "no stored config,
reset is coming" — it does **not** pass `O_CREAT`, because
`create_config_file_if_needed()` decides between resetting and extending by
stat'ing the file, and a zero-length file would misreport that.

Timing is fine: `hw_postinit()` runs from the main task before `appl_main`
(`src/os/os.c`), so a SPIFFS mount there is complete before step 2 reads.

**Not related to this mechanism:** `hardware.hxx`, pin maps, SPI/I2C/CAN
instances. Ordinary porting work.

---

## 6. Framework constraints worth knowing

**`MultiConfiguredPC`, `MultiConfiguredConsumer` and
`ConfiguredExclusiveConsumer` fix their internal `size_` to the repetition
count `N` of the config group handed to them**, not to the runtime `size`
argument. Only the `producedEvents_` allocation uses `size`. Passing fewer
than `N` trips `HASSERT(size == N)` and aborts; without that guard it would
under-allocate and overrun. Serving fewer lines than the group declares is
not supported — give each instance its own correctly sized group instead.
This is why the MCP lines are four 32-line segments with four handlers rather
than one 128-line segment.

**A `MemorySpace` that returns 0 bytes without setting an error hangs the
node.** `MemoryConfig`'s `try_read()` does
`else if (error == 0 && read_len) return again();`, so a zero-length
error-free read is retried forever. `ReadOnlyMemoryBlock` avoids this by
reporting `ERROR_OUT_OF_BOUNDS` once the read starts past the end;
`CompositeCdiMemorySpace` does the same. Any custom space must.

**`etc/prog.mk` gates the whole CDI build on finding `ConfigDef`.** Detection
is `grep -l ConfigDef config.hxx config_*.hxx`. Splitting the config so that
`config.hxx` became a pure umbrella include disabled CDI generation entirely
and produced a wall of `undefined reference to openlcb::CDI_SIZE`. A target
with `config_*.hxx` but no `config.hxx` would break the `compile_cdi` rule.

**`StringConfigEntry::write()` silently truncates to `size() - 1`.** The Port
D/E `description` fields are `StringConfigEntry<8>` — 7 usable characters.
MCP line descriptions are `<20>`. Pre-filled names must fit; the longest
generated is `Line 128` at 8 characters, which only fits the MCP field.

**`&` in a CDI name or description** produces XML the configuration tool
cannot parse. Nothing escapes it.

---

## 7. Verification approach

Hardware testing is slow, so most of this was checked on the build host
against the generated `cdi.cxxout`:

- **Assembled stream parses.** Reconstruct the exact byte stream for each
  flag combination from the fragments and feed it to an XML parser. All 20
  combinations (2 × 2 × 5) must parse and contain exactly the expected
  segments — counted structurally from the XML, not by string match. An
  early version of this check matched substrings and reported 15 false
  failures, because the feature-flag *descriptions* mention "Port D
  outputs".
- **Event offsets.** No duplicates, no overlapping 8-byte slots, last event
  ending at or before `CONFIG_SPACE_END`.
- **Factory reset writes do not clobber event IDs.**
  `check_version_and_factory_reset()` assigns event IDs first and *then*
  calls the listener hooks, so the 416 description/numeric writes must not
  intersect any of the 304 extension event slots.
- **Names are not truncated**, given the 8-byte description fields.
- **`CompositeCdiMemorySpace` read logic.** Drain the space at every chunk
  size from 1 to 16 across all enabled/disabled combinations, comparing
  against a reference string. Verify the test fails when the out-of-bounds
  guard is removed, so it is actually covering the hang.

Build `make clean && make` serially when something looks odd. A `-j4` run
failed once with `-Werror=unused-function` purely because a concurrent edit
landed mid-build; it did not reproduce.

---

## 8. Open items

- **MCP line numbering restarts per segment.** Four groups labelled Line 1-32
  rather than one 1-128 run, because `RepName` is per-group. The pre-filled
  descriptions do number continuously (`Line 1` .. `Line 128`).
- **`hidden_servo_5_8`** renders as `<group offset='144'/>`, the reserved
  space form, so it has no name. Correct as is.
- **`num_mcpios` rounds odd values down** via `v & ~1u`. Unreachable from the
  UI now that the field is a dropdown, kept as a backstop for values written
  by other means.

---

## 9. Commit history

Starting point `456d0c46` added the mechanism; everything after made it work
on hardware.

| Commit | What |
|---|---|
| `456d0c46` | initial composable CDI mechanism |
| `f12d6b18` | static `offset()` call, `prog.mk` detection, malformed stream, out-of-bounds guard |
| `d8a5843f` | abort on non-default MCP count; reset before reading flags |
| `b4ba5e1f` | feature flags as dropdowns |
| `ce9b72f8` | event IDs for extension segments; `CANONICAL_VERSION` 0x1211 |
| `46b6d38b` | every optional section independently show/hide-able; 0x1212 |
| `89f556d5` | factory reset reaches the extension segments |
| `38392677` | pre-fill line descriptions instead of blanking |
| `3fec6b01` | name every segment for its contents |
| `6873faad` | config storage that does not exist yet on first boot |

F303 build at `6873faad`: 148940 text, 232 data, 5544 bss; `nucleo_io.bin`
149172 bytes.
