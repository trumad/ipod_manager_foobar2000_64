// Vendored from columns_ui-sdk (https://github.com/reupen/columns_ui-sdk) at
// commit 7b488e2 (window_helper.cpp). Released under the BSD Zero Clause licence
// (see columns_ui-sdk/LICENCE). See container_window_v2.h.

#include "stdafx.h"

namespace ui_helpers {

void print_hex_wide(unsigned val, wchar_t*& out, unsigned bytes)
{
    unsigned n;
    for (n = 0; n < bytes; n++) {
        unsigned char c = (unsigned char)((val >> ((bytes - 1 - n) << 3)) & 0xFF);
        *(out++) = pfc::format_hex_char(c >> 4);
        *(out++) = pfc::format_hex_char(c & 0xF);
    }
    *out = 0;
}

print_guid_wide::print_guid_wide(const GUID& p_guid)
{
    wchar_t* out = m_data;
    print_hex_wide(p_guid.Data1, out, 4);
    *(out++) = '-';
    print_hex_wide(p_guid.Data2, out, 2);
    *(out++) = '-';
    print_hex_wide(p_guid.Data3, out, 2);
    *(out++) = '-';
    print_hex_wide(p_guid.Data4[0], out, 1);
    print_hex_wide(p_guid.Data4[1], out, 1);
    *(out++) = '-';
    print_hex_wide(p_guid.Data4[2], out, 1);
    print_hex_wide(p_guid.Data4[3], out, 1);
    print_hex_wide(p_guid.Data4[4], out, 1);
    print_hex_wide(p_guid.Data4[5], out, 1);
    print_hex_wide(p_guid.Data4[6], out, 1);
    print_hex_wide(p_guid.Data4[7], out, 1);
    *out = 0;
}

void window_class_manager::window_class_release_delayed::callback_run()
{
    g_window_class_manager.class_deref(m_guid);
}

window_class_manager g_window_class_manager;
} // namespace ui_helpers
