#ifndef _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTE_HXX_
#define _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_PORTE_HXX_

#include "config_ext_portd.hxx"

namespace openlcb
{

/// Port E mirrors the Port D arrangement; see config_ext_portd.hxx.

/// NVS origin for the Port E independent-outputs segment.
static constexpr unsigned PORTE_INDIV_ORIGIN =
    PORTD_EXCL_ORIGIN + PortDExclusiveExtension::size();

/// Shown when porte_exclusive == 0.
CDI_GROUP(PortEIndividualExtension,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(PORTE_INDIV_ORIGIN));
CDI_GROUP_ENTRY(porte_consumers, PortEConsumers,
    Name("Port E outputs"),
    Description("8 independently controlled outputs on port E."),
    RepName("Line"));
CDI_GROUP_END();

/// NVS origin for the Port E exclusive-outputs segment.
static constexpr unsigned PORTE_EXCL_ORIGIN =
    PORTE_INDIV_ORIGIN + PortEIndividualExtension::size();

/// Shown when porte_exclusive == 1.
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
