#ifndef _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTD_HXX_
#define _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTD_HXX_

#include "config_base.hxx"

namespace openlcb
{

/// NVS origin for the Port D exclusive extension segment.
/// Placed immediately after the base IoBoardSegment.
static constexpr unsigned PORTD_EXCL_ORIGIN =
    IoBoardSegment::group_opts().get_segment_offset() + IoBoardSegment::size();

using ExclusiveGroup4 = RepeatedGroup<ExclusiveConsumerConfig, 4>;

/// Optional CDI segment describing the Port D exclusive output groups.
/// Included in the CDI stream only when portd_exclusive feature flag is set.
CDI_GROUP(PortDExclusiveExtension,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(PORTD_EXCL_ORIGIN));
CDI_GROUP_ENTRY(portd_excl_1, ExclusiveGroup4,
    Name("Port D exclusive group 1"),
    Description("Lines 1-4 on port D. Only one output is active at a time."),
    RepName("Line"));
CDI_GROUP_ENTRY(portd_excl_2, ExclusiveGroup4,
    Name("Port D exclusive group 2"),
    Description("Lines 5-8 on port D. Only one output is active at a time."),
    RepName("Line"));
CDI_GROUP_END();

} // namespace openlcb

#endif // _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTD_HXX_
