#pragma once

// Helpers that were removed from (or changed in) the foobar2000 SDK, pfc,
// ui_helpers and the Columns UI SDK after the versions previously used by iPod
// manager. They are vendored here unchanged (other than renaming where noted)
// so that behaviour is preserved.

// From columns_ui-sdk (https://github.com/reupen/columns_ui-sdk) at commit
// 7b488e2 (win32_helpers.h). BSD Zero Clause licence (see
// columns_ui-sdk/LICENCE).
#define Tu(x) (pfc::stringcvt::string_utf8_from_os(x).get_ptr())

// From the foobar2000 SDK (https://github.com/reupen/foobar2000-sdk) at commit
// e7e3f6e (shared/shared.h). See sdk-license.txt.
class string_utf8_from_window
{
public:
	string_utf8_from_window(HWND wnd)
	{
		uGetWindowText(wnd,m_data);
	}
	string_utf8_from_window(HWND wnd,UINT id)
	{
		uGetDlgItemText(wnd,id,m_data);
	}
	inline operator const char * () const {return m_data.get_ptr();}
	inline t_size length() const {return m_data.length();}
	inline bool is_empty() const {return length() == 0;}
	inline const char * get_ptr() const { return m_data.get_ptr(); }
	inline const char * c_str() const { return get_ptr(); }
private:
	pfc::string8 m_data;
};

// From ui_helpers (https://github.com/reupen/ui_helpers) at commit b8ab9af
// (handle.h). BSD Zero Clause licence (see ui_helpers/LICENCE).
template <typename t_gdi_type>
class gdi_object_t {
public:
    class gdi_release_t {
    public:
        template <typename t_gdi_type>
        static void release(t_gdi_type handle)
        {
            DeleteObject((t_gdi_type)handle);
        };
        template <typename t_gdi_type>
        static bool is_valid(t_gdi_type handle)
        {
            return handle != nullptr;
        };
        template <typename t_gdi_type>
        static void set_invalid(t_gdi_type& handle)
        {
            handle = nullptr;
        };
    };
    using ptr_t = handle_container_t<t_gdi_type, gdi_release_t>;
};

// From ui_helpers (https://github.com/reupen/ui_helpers) at commit b8ab9af
// (gdi.h). BSD Zero Clause licence (see ui_helpers/LICENCE).
namespace uih {
class PaintScope {
public:
    PaintScope(HWND wnd) : m_wnd(wnd)
    {
        memset(&m_ps, 0, sizeof(PAINTSTRUCT));
        BeginPaint(m_wnd, &m_ps);
    };
    ~PaintScope() { EndPaint(m_wnd, &m_ps); };
    operator const PAINTSTRUCT&() const { return m_ps; };
    const PAINTSTRUCT* operator->() const { return &m_ps; };

private:
    PAINTSTRUCT m_ps;
    HWND m_wnd;
};
} // namespace uih

// From the foobar2000 SDK (https://github.com/reupen/foobar2000-sdk) at commit
// e7e3f6e (SDK/abort_callback.h), where it was named abort_callback_impl. See
// sdk-license.txt. In current SDK versions, the constructor of
// abort_callback_impl uses the abort_notify_manager service, so it can't be
// used in objects constructed during DLL initialisation (before
// foobar2000_get_interface() is called).
class abort_callback_impl_legacy : public abort_callback {
public:
	abort_callback_impl_legacy() : m_aborting(false) {}
	inline void abort() {set_state(true);}
	inline void set() {set_state(true);}
	inline void reset() {set_state(false);}

	void set_state(bool p_state) {m_aborting = p_state; m_event.set_state(p_state);}

	bool is_aborting() const {return m_aborting;}

	abort_callback_event get_abort_event() const {return m_event.get_handle();}

private:
	abort_callback_impl_legacy(const abort_callback_impl_legacy &) = delete;
	const abort_callback_impl_legacy & operator=(const abort_callback_impl_legacy&) = delete;
	
	volatile bool m_aborting;
	pfc::event m_event;
};

// From pfc (https://github.com/reupen/pfc) at commit fe33d08 (string_base.h,
// string_base.cpp and string8_impl.h). See pfc/pfc-license.txt.
// pfc::string_extension is now a function returning pfc::string8, which isn't
// limited to 31 characters; this is the original class.
namespace pfc_legacy {
	class string_extension
	{
		char buffer[32];
	public:
		inline const char * get_ptr() const {return buffer;}
		inline t_size length() const {return strlen(buffer);}
		inline operator const char * () const {return buffer;}
		inline const char * toString() const {return buffer;}
		explicit string_extension(const char * src)
		{
			buffer[0]=0;
			const char * start = src + pfc::scan_filename(src);
			const char * end = start + strlen(start);
			const char * ptr = end-1;
			while(ptr>start && *ptr!='.')
			{
				if (*ptr=='?') end=ptr;
				ptr--;
			}

			if (ptr>=start && *ptr=='.')
			{
				ptr++;
				t_size len = end-ptr;
				if (len<PFC_TABSIZE(buffer))
				{
					memcpy(buffer,ptr,len*sizeof(char));
					buffer[len]=0;
				}
			}
		}
	};

	// Was pfc::string8_t::fix_filename_chars(). Replaces "bad" characters; the
	// leave parameter can be used to keep e.g. path separators.
	inline void fix_filename_chars(pfc::string8 & p_string, char def = '_', char leave = 0)
	{
		const t_size used = p_string.length();
		for (t_size n = 0; n < used; n++)
			if (p_string.get_ptr()[n] != leave && pfc::is_path_bad_char(p_string.get_ptr()[n])) p_string.set_char(n, def);
	}
} // namespace pfc_legacy
