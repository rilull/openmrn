#pragma once

/// Included by CompileCdiMain.cxx when HAVE_CDI_EXTENSIONS is defined.
/// Declares render_cdi_extensions() which emits C++ symbols for each optional
/// CDI segment fragment.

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

    auto collect = [](auto &ext) {
        std::vector<unsigned> events;
        ext.handle_events([&events](unsigned o) { events.push_back(o); });
        return events;
    };

    {
        openlcb::PortDExclusiveExtension ext(openlcb::PORTD_EXCL_ORIGIN);
        std::string payload;
        ext.config_renderer().render_cdi(&payload);
        emit("openlcb", "CDI_EXT_PORTD", payload, openlcb::PORTD_EXCL_ORIGIN,
            collect(ext));
    }
    {
        openlcb::PortEExclusiveExtension ext(openlcb::PORTE_EXCL_ORIGIN);
        std::string payload;
        ext.config_renderer().render_cdi(&payload);
        emit("openlcb", "CDI_EXT_PORTE", payload, openlcb::PORTE_EXCL_ORIGIN,
            collect(ext));
    }
    {
        openlcb::McpIoExtension ext(openlcb::MCPIOS_ORIGIN);
        std::string payload;
        ext.config_renderer().render_cdi(&payload);
        emit("openlcb", "CDI_EXT_MCPIOS", payload, openlcb::MCPIOS_ORIGIN,
            collect(ext));
    }
}
