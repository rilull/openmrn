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

/// Feature flags stored in NVS. Read at boot to determine which CDI
/// extension segments to include and which driver objects to create.
CDI_GROUP(FeatureFlags, Name("Feature flags"),
    Description("Controls which optional features are enabled. "
                "Changes take effect after reboot."));
CDI_GROUP_ENTRY(portd_exclusive, Uint8ConfigEntry,
    Name("Port D exclusive outputs"),
    Description("1 = Port D outputs 1-8 are grouped into two mutually "
                "exclusive groups of 4. 0 = Port D outputs work "
                "independently."),
    Default(1), Min(0), Max(1));
CDI_GROUP_ENTRY(porte_exclusive, Uint8ConfigEntry,
    Name("Port E exclusive outputs"),
    Description("1 = Port E outputs 1-8 are grouped into two mutually "
                "exclusive groups of 4. 0 = Port E outputs work "
                "independently."),
    Default(1), Min(0), Max(1));
CDI_GROUP_ENTRY(num_mcpios, Uint8ConfigEntry,
    Name("Number of MCP23017 expanders"),
    Description("Number of MCP23017 I/O expander chips installed (0, 2, 4, "
                "6, or 8). Each chip adds 16 configurable I/O lines."),
    Default(8), Min(0), Max(8));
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
CDI_GROUP(IoBoardSegment, Segment(MemoryConfigDefs::SPACE_CONFIG), Offset(128));
CDI_GROUP_ENTRY(internal_config, InternalConfigData);
CDI_GROUP_ENTRY(feature_flags, FeatureFlags);
CDI_GROUP_ENTRY(nucleo_onboard, NucleoGroup);
CDI_GROUP_ENTRY(direct_consumers, DirectConsumers,
    Name("Tortoise/Hi-Power outputs"), RepName("Line"));
CDI_GROUP_ENTRY(servo_consumers, ServoConsumers,
    Name("Servo Pin outputs"), Description("3-pin servo outputs."),
    RepName("Line"));
CDI_GROUP_ENTRY(hidden_servo_5_8, ServoConsumers, Hidden(true));
CDI_GROUP_ENTRY(portd_consumers, PortDConsumers,
    Name("Port D outputs"),
    Description("8 outputs on Port D. Exclusive grouping controlled by "
                "feature flags."),
    RepName("Line"));
CDI_GROUP_ENTRY(porte_consumers, PortEConsumers,
    Name("Port E outputs"),
    Description("8 outputs on Port E. Exclusive grouping controlled by "
                "feature flags."),
    RepName("Line"));
CDI_GROUP_ENTRY(portab_producers, PortABProducers,
    Name("Port A/B inputs"),
    Description("Line 1-8 is port A, Line 9-16 is port B"),
    RepName("Line"));
CDI_GROUP_END();

/// Bump whenever the NVS layout changes to force a factory reset on upgrade.
static constexpr uint16_t CANONICAL_VERSION = 0x1210;

CDI_GROUP(ConfigDef, MainCdi());
CDI_GROUP_ENTRY(ident, Identification);
CDI_GROUP_ENTRY(acdi, Acdi);
CDI_GROUP_ENTRY(userinfo, UserInfoSegment);
CDI_GROUP_ENTRY(seg, IoBoardSegment);
CDI_GROUP_END();

} // namespace openlcb

#endif // _APPLICATIONS_NUCLEO_IO_F303_CONFIG_BASE_HXX_
