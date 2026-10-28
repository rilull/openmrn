#pragma once

/// Included by CompileCdiMain.cxx when HAVE_CDI_EXTENSIONS is defined.
/// Declares render_cdi_extensions() which emits C++ symbols for each optional
/// CDI segment fragment: the rendered XML, its length, its NVS origin, and the
/// config-space offsets of the Event IDs it contains.

#include <vector>

#include "config_ext_portd.hxx"
#include "config_ext_porte.hxx"
#include "config_ext_mcpios.hxx"

inline void render_cdi_extensions()
{
    auto emit = [](const char *ns, const char *name,
                    const std::string &xml, unsigned origin,
                    const std::vector<unsigned> &events) {
        printf("namespace %s {\n\n", ns);
        printf("extern const char %s_DATA[];\n", name);
        printf("// This is a C++11 raw string.\n");
        printf("const char %s_DATA[] = R\"xmlpayload(%s)xmlpayload\";\n",
            name, xml.c_str());
        printf("extern const size_t %s_SIZE;\n", name);
        printf("extern const size_t %s_SIZE = sizeof(%s_DATA);\n",
            name, name);
        printf("extern const unsigned %s_ORIGIN = %u;\n", name, origin);
        // Config-space offsets of every Event ID in this segment, in the
        // same zero-terminated form as CDI_EVENT_OFFSETS. The main CDI's
        // array is generated from ConfigDef, which does not contain the
        // extension segments, so without these the extension event slots
        // would never be assigned unique IDs on a factory reset.
        printf("extern const uint16_t %s_EVENT_OFFSETS[];\n", name);
        printf("const uint16_t %s_EVENT_OFFSETS[] = {\n  ", name);
        for (unsigned o : events)
        {
            printf("%u, ", o);
        }
        printf("0};\n");
        printf("\n}  // namespace %s\n\n", ns);
    };

    /// Renders one extension segment and emits all of its symbols.
    auto render = [&emit](auto ext, const char *name, unsigned origin) {
        std::string payload;
        ext.config_renderer().render_cdi(&payload);
        std::vector<unsigned> events;
        ext.handle_events([&events](unsigned o) { events.push_back(o); });
        emit("openlcb", name, payload, origin, events);
    };

    render(openlcb::PortDIndividualExtension(openlcb::PORTD_INDIV_ORIGIN),
        "CDI_EXT_PORTD_INDIV", openlcb::PORTD_INDIV_ORIGIN);
    render(openlcb::PortDExclusiveExtension(openlcb::PORTD_EXCL_ORIGIN),
        "CDI_EXT_PORTD_EXCL", openlcb::PORTD_EXCL_ORIGIN);
    render(openlcb::PortEIndividualExtension(openlcb::PORTE_INDIV_ORIGIN),
        "CDI_EXT_PORTE_INDIV", openlcb::PORTE_INDIV_ORIGIN);
    render(openlcb::PortEExclusiveExtension(openlcb::PORTE_EXCL_ORIGIN),
        "CDI_EXT_PORTE_EXCL", openlcb::PORTE_EXCL_ORIGIN);
    render(openlcb::McpIoExtension1(openlcb::MCPIOS1_ORIGIN),
        "CDI_EXT_MCPIOS1", openlcb::MCPIOS1_ORIGIN);
    render(openlcb::McpIoExtension2(openlcb::MCPIOS2_ORIGIN),
        "CDI_EXT_MCPIOS2", openlcb::MCPIOS2_ORIGIN);
    render(openlcb::McpIoExtension3(openlcb::MCPIOS3_ORIGIN),
        "CDI_EXT_MCPIOS3", openlcb::MCPIOS3_ORIGIN);
    render(openlcb::McpIoExtension4(openlcb::MCPIOS4_ORIGIN),
        "CDI_EXT_MCPIOS4", openlcb::MCPIOS4_ORIGIN);
}
