#ifndef _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTE_HXX_
#define _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTE_HXX_

#include "config_ext_portd.hxx"

namespace openlcb
{

/// NVS origin for the Port E exclusive extension segment.
/// Placed immediately after the Port D exclusive extension.
static constexpr unsigned PORTE_EXCL_ORIGIN =
    PORTD_EXCL_ORIGIN + PortDExclusiveExtension::size();

/// Optional CDI segment describing the Port E exclusive output groups.
/// Included in the CDI stream only when porte_exclusive feature flag is set.
CDI_GROUP(PortEExclusiveExtension,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(PORTE_EXCL_ORIGIN));
CDI_GROUP_ENTRY(porte_excl_1, ExclusiveGroup4,
    Name("Port E exclusive group 1"),
    Description("Lines 1-4 on port E. Only one output is active at a time."),
    RepName("Line"));
CDI_GROUP_ENTRY(porte_excl_2, ExclusiveGroup4,
    Name("Port E exclusive group 2"),
    Description("Lines 5-8 on port E. Only one output is active at a time."),
    RepName("Line"));
CDI_GROUP_END();

} // namespace openlcb

#endif // _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTE_HXX_
