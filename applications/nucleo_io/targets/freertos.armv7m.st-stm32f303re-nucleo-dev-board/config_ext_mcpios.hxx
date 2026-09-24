#ifndef _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_MCPIOS_HXX_
#define _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_MCPIOS_HXX_

#include "config_ext_porte.hxx"

namespace openlcb
{

/// Maximum number of MCP23017 channels. Fixed at 8 chips × 16 I/O = 128
/// lines so the NVS allocation is always the same size regardless of the
/// runtime num_mcpios flag.
static constexpr unsigned MAX_MCP_CHANNELS = 128;

/// NVS origin for the MCP23017 extension segment.
/// Placed immediately after the Port E exclusive extension.
static constexpr unsigned MCPIOS_ORIGIN =
    PORTE_EXCL_ORIGIN + PortEExclusiveExtension::size();

using Ext0PCMax = RepeatedGroup<PCConfig, MAX_MCP_CHANNELS>;

/// Optional CDI segment describing all MCP23017 I/O lines.
/// Included in the CDI stream only when num_mcpios > 0.
CDI_GROUP(McpIoExtension,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(MCPIOS_ORIGIN));
CDI_GROUP_ENTRY(ext0_pc, Ext0PCMax,
    Name("IO Expansion Board with MCP23017 Lines"),
    Description("Line 1-8 is port Even/A, Line 9-16 is port Even/B, "
                "Line 17-24 is Odd/A, Line 25-32 is Odd/B. Additional "
                "MCPs follow this similar paradigm."),
    RepName("Line"));
CDI_GROUP_END();

/// End address of the entire CONFIG space. Used to size the EEPROM file.
static constexpr unsigned CONFIG_SPACE_END =
    MCPIOS_ORIGIN + McpIoExtension::size();

} // namespace openlcb

#endif // _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_MCPIOS_HXX_
