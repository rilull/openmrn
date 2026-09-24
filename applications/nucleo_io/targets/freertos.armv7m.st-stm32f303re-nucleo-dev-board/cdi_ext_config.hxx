#pragma once

/// Included by CompileCdiMain.cxx when HAVE_CDI_EXTENSIONS is defined.
/// Declares render_cdi_extensions() which emits C++ symbols for each optional
/// CDI segment fragment.

#include "config_ext_portd.hxx"
#include "config_ext_porte.hxx"
#include "config_ext_mcpios.hxx"

inline void render_cdi_extensions()
{
    auto emit = [](const char *ns, const char *name,
                    const std::string &xml, unsigned origin) {
        printf("namespace %s {\n\n", ns);
        printf("extern const char %s_DATA[];\n", name);
        printf("// This is a C++11 raw string.\n");
        printf("const char %s_DATA[] = R\"xmlpayload(%s)xmlpayload\";\n",
            name, xml.c_str());
        printf("extern const size_t %s_SIZE;\n", name);
        printf("extern const size_t %s_SIZE = sizeof(%s_DATA);\n",
            name, name);
        printf("extern const unsigned %s_ORIGIN = %u;\n", name, origin);
        printf("\n}  // namespace %s\n\n", ns);
    };

    {
        openlcb::PortDExclusiveExtension ext(openlcb::PORTD_EXCL_ORIGIN);
        std::string payload;
        ext.config_renderer().render_cdi(&payload);
        emit("openlcb", "CDI_EXT_PORTD", payload, openlcb::PORTD_EXCL_ORIGIN);
    }
    {
        openlcb::PortEExclusiveExtension ext(openlcb::PORTE_EXCL_ORIGIN);
        std::string payload;
        ext.config_renderer().render_cdi(&payload);
        emit("openlcb", "CDI_EXT_PORTE", payload, openlcb::PORTE_EXCL_ORIGIN);
    }
    {
        openlcb::McpIoExtension ext(openlcb::MCPIOS_ORIGIN);
        std::string payload;
        ext.config_renderer().render_cdi(&payload);
        emit("openlcb", "CDI_EXT_MCPIOS", payload, openlcb::MCPIOS_ORIGIN);
    }
}
