#ifndef _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_MCPIOS_HXX_
#define _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_MCPIOS_HXX_

#include "config_ext_porte.hxx"

namespace openlcb
{

/// The MCP23017 expanders are installed in pairs, each pair contributing 32
/// I/O lines. The lines are described by four equally sized segments rather
/// than one, so the CDI can carry exactly as many as the num_mcpios feature
/// flag calls for. Splitting here also lets each segment be driven by its own
/// 32-line MultiConfiguredPC, which is what that class requires: it fixes its
/// internal size to the repetition count of the group it is handed.
///
/// The NVS allocation is fixed at the full 128 lines regardless of the flag,
/// so the four origins are constant and enabling another pair later never
/// moves the lines already configured.

/// I/O lines contributed by one pair of MCP23017 chips.
static constexpr unsigned MCP_LINES_PER_PAIR = 32;

/// Number of chip pairs described.
static constexpr unsigned MCP_PAIRS = 4;

/// Total MCP channels across all pairs.
static constexpr unsigned MAX_MCP_CHANNELS = MCP_LINES_PER_PAIR * MCP_PAIRS;

using McpPairPC = RepeatedGroup<PCConfig, MCP_LINES_PER_PAIR>;

static constexpr unsigned MCPIOS1_ORIGIN =
    PORTE_EXCL_ORIGIN + PortEExclusiveExtension::size();

/// Shown when num_mcpios >= 2.
CDI_GROUP(McpIoExtension1,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(MCPIOS1_ORIGIN),
    Name("MCP23017 Chips 1-2"),
    Description("The 32 I/O lines on expander chips 1 and 2, board lines "
                "1-32. Shown because Number of MCP23017 expanders is 2 "
                "or more."));
CDI_GROUP_ENTRY(ext_pc, McpPairPC,
    Name("Lines 1-32"),
    Description("Line 1-8 is chip 1 port A, line 9-16 is chip 1 port B, "
                "line 17-24 is chip 2 port A, line 25-32 is chip 2 port B."),
    RepName("Line"));
CDI_GROUP_END();

static constexpr unsigned MCPIOS2_ORIGIN =
    MCPIOS1_ORIGIN + McpIoExtension1::size();

/// Shown when num_mcpios >= 4.
CDI_GROUP(McpIoExtension2,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(MCPIOS2_ORIGIN),
    Name("MCP23017 Chips 3-4"),
    Description("The 32 I/O lines on expander chips 3 and 4, board lines "
                "33-64. Shown because Number of MCP23017 expanders is 4 "
                "or more."));
CDI_GROUP_ENTRY(ext_pc, McpPairPC,
    Name("Lines 33-64"),
    Description("Line 1-8 is chip 3 port A, line 9-16 is chip 3 port B, "
                "line 17-24 is chip 4 port A, line 25-32 is chip 4 port B."),
    RepName("Line"));
CDI_GROUP_END();

static constexpr unsigned MCPIOS3_ORIGIN =
    MCPIOS2_ORIGIN + McpIoExtension2::size();

/// Shown when num_mcpios >= 6.
CDI_GROUP(McpIoExtension3,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(MCPIOS3_ORIGIN),
    Name("MCP23017 Chips 5-6"),
    Description("The 32 I/O lines on expander chips 5 and 6, board lines "
                "65-96. Shown because Number of MCP23017 expanders is 6 "
                "or more."));
CDI_GROUP_ENTRY(ext_pc, McpPairPC,
    Name("Lines 65-96"),
    Description("Line 1-8 is chip 5 port A, line 9-16 is chip 5 port B, "
                "line 17-24 is chip 6 port A, line 25-32 is chip 6 port B."),
    RepName("Line"));
CDI_GROUP_END();

static constexpr unsigned MCPIOS4_ORIGIN =
    MCPIOS3_ORIGIN + McpIoExtension3::size();

/// Shown when num_mcpios >= 8.
CDI_GROUP(McpIoExtension4,
    Segment(MemoryConfigDefs::SPACE_CONFIG),
    Offset(MCPIOS4_ORIGIN),
    Name("MCP23017 Chips 7-8"),
    Description("The 32 I/O lines on expander chips 7 and 8, board lines "
                "97-128. Shown because Number of MCP23017 expanders is 8 "
                "or more."));
CDI_GROUP_ENTRY(ext_pc, McpPairPC,
    Name("Lines 97-128"),
    Description("Line 1-8 is chip 7 port A, line 9-16 is chip 7 port B, "
                "line 17-24 is chip 8 port A, line 25-32 is chip 8 port B."),
    RepName("Line"));
CDI_GROUP_END();

/// End address of the entire CONFIG space. Used to size the EEPROM file.
static constexpr unsigned CONFIG_SPACE_END =
    MCPIOS4_ORIGIN + McpIoExtension4::size();

} // namespace openlcb

#endif // _APPLICATIONS_NUCLEO_IO_F303_CONFIG_EXT_MCPIOS_HXX_
