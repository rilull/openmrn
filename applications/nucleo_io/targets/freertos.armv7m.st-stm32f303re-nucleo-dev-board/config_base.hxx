#ifndef _APPLICATIONS_NUCLEO_IO_F303_CONFIG_BASE_HXX_
#define _APPLICATIONS_NUCLEO_IO_F303_CONFIG_BASE_HXX_

#include "openlcb/ConfigRepresentation.hxx"
#include "openlcb/ConfiguredConsumer.hxx"
#include "openlcb/ConfiguredExclusiveConsumer.hxx"
#include "openlcb/ConfiguredProducer.hxx"
#include "openlcb/MemoryConfig.hxx"
#include "openlcb/MultiConfiguredPC.hxx"
#include "openlcb/ServoConsumerConfig.hxx"

namespace openlcb
{

extern const SimpleNodeStaticValues SNIP_STATIC_DATA = {
    4, "OpenMRN", "OpenLCB DevKit + Nucleo F303 dev board", "Rev A", "1.03"};

/// Selectable values for the exclusive-output feature flags. Rendered as a
/// <map> inside the <int>, which presents a fixed dropdown in the
/// configuration tool rather than a free-entry numeric field.
static const char EXCLUSIVE_MODE_MAP[] =
    "<relation><property>0</property><value>Independent</value></relation>"
    "<relation><property>1</property><value>Exclusive groups of 4</value>"
    "</relation>";

/// Selectable expander counts. Only even counts are offered: the chips are
/// installed in pairs, and the firmware rounds odd values down anyway.
static const char NUM_MCPIOS_MAP[] =
    "<relation><property>0</property><value>0 - none</value></relation>"
    "<relation><property>2</property><value>2 chips (32 lines)</value>"
    "</relation>"
    "<relation><property>4</property><value>4 chips (64 lines)</value>"
    "</relation>"
    "<relation><property>6</property><value>6 chips (96 lines)</value>"
    "</relation>"
    "<relation><property>8</property><value>8 chips (128 lines)</value>"
    "</relation>";

/// Feature flags stored in NVS. Read at boot to determine which CDI
/// extension segments to include and which driver objects to create.
CDI_GROUP(FeatureFlags, Name("Feature flags"),
    Description("Controls which optional features are enabled. "
                "Changes take effect after reboot."));
CDI_GROUP_ENTRY(portd_exclusive, Uint8ConfigEntry,
    Name("Port D exclusive outputs"),
    Description("Exclusive groups of 4: Port D outputs 1-8 form two "
                "mutually exclusive groups of 4, so only one output in "
                "each group is active at a time. Independent: Port D "
                "outputs work individually."),
    MapValues(EXCLUSIVE_MODE_MAP), Default(1), Min(0), Max(1));
CDI_GROUP_ENTRY(porte_exclusive, Uint8ConfigEntry,
    Name("Port E exclusive outputs"),
    Description("Exclusive groups of 4: Port E outputs 1-8 form two "
                "mutually exclusive groups of 4, so only one output in "
                "each group is active at a time. Independent: Port E "
                "outputs work individually."),
    MapValues(EXCLUSIVE_MODE_MAP), Default(1), Min(0), Max(1));
CDI_GROUP_ENTRY(num_mcpios, Uint8ConfigEntry,
    Name("Number of MCP23017 expanders"),
    Description("Number of MCP23017 I/O expander chips installed. Each "
                "chip adds 16 configurable I/O lines."),
    MapValues(NUM_MCPIOS_MAP), Default(8), Min(0), Max(8));
CDI_GROUP_END();

CDI_GROUP(NucleoGroup, Name("Nucleo peripherals"),
    Description("These are physically located on the nucleo CPU daughterboard."));
CDI_GROUP_ENTRY(green_led, ConsumerConfig, Name("Nucleo user LED"),
    Description("Green led (LD2)."));
CDI_GROUP_ENTRY(user_btn, ProducerConfig, Name("USER button"),
    Description("Button with blue cap."));
CDI_GROUP_END();

using DirectConsumers = RepeatedGroup<ConsumerConfig, 8>;
using PortDConsumers = RepeatedGroup<ConsumerConfig, 8>;
using PortEConsumers = RepeatedGroup<ConsumerConfig, 8>;
using PortABProducers = RepeatedGroup<ProducerConfig, 16>;
using ServoConsumers = RepeatedGroup<ServoConsumerConfig, 4>;

/// Main configuration segment. Always present regardless of feature flags.
CDI_GROUP(IoBoardSegment, Segment(MemoryConfigDefs::SPACE_CONFIG), Offset(128),
    Name("Base Node Configuration"),
    Description("Settings always present on this board, independent of the "
                "feature flags."));
CDI_GROUP_ENTRY(internal_config, InternalConfigData);
CDI_GROUP_ENTRY(feature_flags, FeatureFlags);
CDI_GROUP_ENTRY(nucleo_onboard, NucleoGroup);
CDI_GROUP_ENTRY(direct_consumers, DirectConsumers,
    Name("Tortoise/Hi-Power outputs"), RepName("Line"));
CDI_GROUP_ENTRY(servo_consumers, ServoConsumers,
    Name("Servo Pin outputs"), Description("3-pin servo outputs."),
    RepName("Line"));
CDI_GROUP_ENTRY(hidden_servo_5_8, ServoConsumers, Hidden(true));
// Port D and Port E outputs are not here. Each port has an independent and
// an exclusive variant, and only the one matching the feature flag is shown,
// so each lives in its own extension segment that can be included or
// omitted from the CDI stream. See config_ext_portd.hxx / config_ext_porte.hxx.
CDI_GROUP_ENTRY(portab_producers, PortABProducers,
    Name("Port A/B inputs"),
    Description("Line 1-8 is port A, Line 9-16 is port B"),
    RepName("Line"));
CDI_GROUP_END();

/// Bump whenever the NVS layout changes, or whenever stored values must be
/// re-initialized, to force a factory reset on upgrade.
/// 0x1211: the extension segments' event IDs were never assigned on reset
/// (their offsets were missing from the event list), so they all read back
/// identical. Forces a reset that now covers them.
/// 0x1212: Port D/E outputs moved out of this segment into per-mode
/// extension segments, and the MCP segment split into four. Every offset
/// past hidden_servo_5_8 moved.
static constexpr uint16_t CANONICAL_VERSION = 0x1212;

CDI_GROUP(ConfigDef, MainCdi());
CDI_GROUP_ENTRY(ident, Identification);
CDI_GROUP_ENTRY(acdi, Acdi);
CDI_GROUP_ENTRY(userinfo, UserInfoSegment, Name("Node Name"),
    Description("The name and description identifying this node in network "
                "browsers."));
CDI_GROUP_ENTRY(seg, IoBoardSegment);
CDI_GROUP_END();

} // namespace openlcb

#endif // _APPLICATIONS_NUCLEO_IO_F303_CONFIG_BASE_HXX_
