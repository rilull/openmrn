#ifndef _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTD_HXX_
#define _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTD_HXX_

#include "config_base.hxx"

namespace openlcb
{

/// Port D has two mutually exclusive presentations of the same eight
/// physical outputs, selected by the portd_exclusive feature flag. Each gets
/// its own segment so the CDI stream can carry exactly one of them. Both
/// keep a separate NVS region, so switching modes does not disturb the
/// configuration stored for the other mode.

/// NVS origin for the Port D independent-outputs segment.
/// Placed immediately after the base IoBoardSegment.
static constexpr unsigned PORTD_INDIV_ORIGIN =
    IoBoardSegment::group_opts().get_segment_offset() + IoBoardSegment::size();

/// Shown when portd_exclusive == 0.
CDI_GROUP(PortDIndividualExtension,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(PORTD_INDIV_ORIGIN),
    Name("Port D Independent"),
    Description("Eight individually controlled outputs on port D. Shown "
                "because Port D exclusive outputs is set to Independent."));
CDI_GROUP_ENTRY(portd_consumers, PortDConsumers,
    Name("Lines 1-8"),
    Description("Each line switches on and off independently of the rest."),
    RepName("Line"));
CDI_GROUP_END();

using ExclusiveGroup4 = RepeatedGroup<ExclusiveConsumerConfig, 4>;

/// NVS origin for the Port D exclusive-outputs segment.
static constexpr unsigned PORTD_EXCL_ORIGIN =
    PORTD_INDIV_ORIGIN + PortDIndividualExtension::size();

/// Shown when portd_exclusive == 1.
CDI_GROUP(PortDExclusiveExtension,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(PORTD_EXCL_ORIGIN),
    Name("Port D Exclusive"),
    Description("The eight port D outputs in two mutually exclusive sets of "
                "four. Shown because Port D exclusive outputs is set to "
                "Exclusive groups of 4."));
CDI_GROUP_ENTRY(portd_excl_1, ExclusiveGroup4,
    Name("Group 1"),
    Description("Lines 1-4. Only one of these four outputs is active at a "
                "time."),
    RepName("Line"));
CDI_GROUP_ENTRY(portd_excl_2, ExclusiveGroup4,
    Name("Group 2"),
    Description("Lines 5-8. Only one of these four outputs is active at a "
                "time."),
    RepName("Line"));
CDI_GROUP_END();

} // namespace openlcb

#endif // _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTD_HXX_
