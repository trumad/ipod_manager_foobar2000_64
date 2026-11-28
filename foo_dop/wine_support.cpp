#include "stdafx.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "ipod_manager.h"
#include "wine_support.h"

namespace wine_support
{
namespace
{
	typedef const char * (CDECL * wine_get_version_t)();
	typedef char * (CDECL * wine_get_unix_file_name_t)(LPCWSTR);

	wine_get_version_t get_wine_get_version()
	{
		HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
		return ntdll ? reinterpret_cast<wine_get_version_t>(GetProcAddress(ntdll, "wine_get_version")) : nullptr;
	}

	// Models are from the libgpod model table (ipod_info_table in
	// src/itdb_device.c; identical in libgpod 0.8.3 and fadingred/libgpod).
	// The iPod 5G and 5.5G share USB PID 0x1209, which g_check_devid_is_ipod()
	// maps to ipod_5g, so both use ipod_5g here.
	struct model_entry_t
	{
		const char * number;
		t_ipod_model model;
		ipod_models::t_model generation;
		t_uint32 submodel;
		t_uint32 family_id;
		unsigned capacity_gb;
		const char * name;
	};

	const model_entry_t g_models[] =
	{
		{"A002", ipod_5g, ipod_models::ipod_5g, ipod_models::ipod_5g_white, 6, 30, "iPod 5G"},
		{"A146", ipod_5g, ipod_models::ipod_5g, ipod_models::ipod_5g_black, 6, 30, "iPod 5G"},
		{"A003", ipod_5g, ipod_models::ipod_5g, ipod_models::ipod_5g_white, 6, 60, "iPod 5G"},
		{"A147", ipod_5g, ipod_models::ipod_5g, ipod_models::ipod_5g_black, 6, 60, "iPod 5G"},
		{"A452", ipod_5g, ipod_models::ipod_5g, ipod_models::ipod_5g_u2, 6, 30, "iPod 5G"},
		{"A444", ipod_5g, ipod_models::ipod_5_5g, ipod_models::ipod_5g_white, 6, 30, "iPod 5.5G"},
		{"A446", ipod_5g, ipod_models::ipod_5_5g, ipod_models::ipod_5g_black, 6, 30, "iPod 5.5G"},
		{"A664", ipod_5g, ipod_models::ipod_5_5g, ipod_models::ipod_5g_u2, 6, 30, "iPod 5.5G"},
		{"A448", ipod_5g, ipod_models::ipod_5_5g, ipod_models::ipod_5g_white, 6, 80, "iPod 5.5G"},
		{"A450", ipod_5g, ipod_models::ipod_5_5g, ipod_models::ipod_5g_black, 6, 80, "iPod 5.5G"},
	};

	// Device properties used for the iPod 5G and 5.5G when the device XML (SCSI
	// inquiry, used on Windows) isn't available. These are the ImageSpecifications,
	// AlbumArt and ChapterImageSpecs of the device XML returned by iPod 5G
	// (FamilyID 6, UpdaterFamilyID 13) and 5.5G (UpdaterFamilyID 25) devices,
	// verbatim. The device XML has no DBVersion or other keys that
	// g_get_checkpoint_device_info() reads, apart from FireWireGUID, which is
	// added from SysInfo. This is parsed by the same code as the device XML on
	// Windows.
	const char g_video_xml_head[] =
		"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
		"<!DOCTYPE plist PUBLIC \"-//Apple Computer//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
		"<plist version=\"1.0\">\n"
		"<dict>\n";

	const char g_video_xml_body[] = R"(	<key>ImageSpecifications</key>
	<array>
		<key>1019</key>
		<dict>
			<key>FormatId</key>
			<integer>1019</integer>
			<key>DisplayWidth</key>
			<integer>720</integer>
			<key>RenderWidth</key>
			<integer>640</integer>
			<key>RenderHeight</key>
			<integer>480</integer>
			<key>PixelFormat</key>
			<string>32767579</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>1</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<false/>
			<key>AlignRowBytes</key>
			<false/>
		</dict>
		<key>1015</key>
		<dict>
			<key>FormatId</key>
			<integer>1015</integer>
			<key>RenderWidth</key>
			<integer>130</integer>
			<key>RenderHeight</key>
			<integer>88</integer>
			<key>PixelFormat</key>
			<string>4C353635</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>0</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<false/>
			<key>AlignRowBytes</key>
			<true/>
			<key>BackColor</key>
			<string>00000000</string>
		</dict>
		<key>1024</key>
		<dict>
			<key>FormatId</key>
			<integer>1024</integer>
			<key>RenderWidth</key>
			<integer>320</integer>
			<key>RenderHeight</key>
			<integer>240</integer>
			<key>PixelFormat</key>
			<string>4C353635</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>0</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<false/>
			<key>AlignRowBytes</key>
			<true/>
			<key>Rotation</key>
			<integer>0</integer>
		</dict>
		<key>1036</key>
		<dict>
			<key>FormatId</key>
			<integer>1036</integer>
			<key>RenderWidth</key>
			<integer>50</integer>
			<key>RenderHeight</key>
			<integer>41</integer>
			<key>PixelFormat</key>
			<string>4C353635</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>0</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<true/>
			<key>AlignRowBytes</key>
			<true/>
			<key>BackColor</key>
			<string>00000000</string>
		</dict>
	</array>
	<key>AlbumArt</key>
	<array>
		<key>1028</key>
		<dict>
			<key>FormatId</key>
			<integer>1028</integer>
			<key>RenderWidth</key>
			<integer>100</integer>
			<key>RenderHeight</key>
			<integer>100</integer>
			<key>PixelFormat</key>
			<string>4C353635</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>0</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<false/>
			<key>AlignRowBytes</key>
			<true/>
			<key>BackColor</key>
			<string>FFFFFFFF</string>
		</dict>
		<key>1029</key>
		<dict>
			<key>FormatId</key>
			<integer>1029</integer>
			<key>RenderWidth</key>
			<integer>200</integer>
			<key>RenderHeight</key>
			<integer>200</integer>
			<key>PixelFormat</key>
			<string>4C353635</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>0</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<false/>
			<key>AlignRowBytes</key>
			<true/>
			<key>BackColor</key>
			<string>FFFFFFFF</string>
		</dict>
	</array>
	<key>ChapterImageSpecs</key>
	<array>
		<key>1028</key>
		<dict>
			<key>FormatId</key>
			<integer>1028</integer>
			<key>RenderWidth</key>
			<integer>100</integer>
			<key>RenderHeight</key>
			<integer>100</integer>
			<key>PixelFormat</key>
			<string>4C353635</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>0</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<false/>
			<key>AlignRowBytes</key>
			<true/>
			<key>BackColor</key>
			<string>FFFFFFFF</string>
		</dict>
		<key>1029</key>
		<dict>
			<key>FormatId</key>
			<integer>1029</integer>
			<key>RenderWidth</key>
			<integer>200</integer>
			<key>RenderHeight</key>
			<integer>200</integer>
			<key>PixelFormat</key>
			<string>4C353635</string>
			<key>Interlaced</key>
			<false/>
			<key>ColorAdjustment</key>
			<integer>0</integer>
			<key>GammaAdjustment</key>
			<real>2.2</real>
			<key>Crop</key>
			<false/>
			<key>AlignRowBytes</key>
			<true/>
			<key>BackColor</key>
			<string>FFFFFFFF</string>
		</dict>
	</array>)";

	const char g_video_xml_tail[] = "\n</dict>\n</plist>\n";

	void get_video_builtin_xml(const char * firewire_guid, pfc::string8 & p_out)
	{
		p_out = g_video_xml_head;
		if (*firewire_guid)
			p_out << "\t<key>FireWireGUID</key>\n\t<string>" << firewire_guid << "</string>\n";
		p_out << g_video_xml_body << g_video_xml_tail;
	}

	struct sysinfo_t
	{
		pfc::string8 model_number;
		pfc::string8 firewire_guid;
		pfc::string8 visible_build;
		ipod_info info;
	};

	struct device_record_t
	{
		pfc::string8 unix_path;
		pfc::string8 properties_source;
		const model_entry_t * model{};
	};

	critical_section g_records_sync;
	std::map<char, device_record_t> g_records;

	void trim(pfc::string8 & p_str)
	{
		t_size start = 0, end = p_str.get_length();
		while (start < end && (p_str[start] == ' ' || p_str[start] == '\t' || p_str[start] == '\r'))
			start++;
		while (end > start && (p_str[end - 1] == ' ' || p_str[end - 1] == '\t' || p_str[end - 1] == '\r'))
			end--;
		p_str = pfc::string8(p_str.get_ptr() + start, end - start);
	}

	// Same "Key: value" line format as g_get_device_info_from_sysinfo().
	bool get_sysinfo_value(const pfc::array_t<t_uint8> & p_data, const char * p_key, pfc::string8 & p_out)
	{
		const char * ptr = reinterpret_cast<const char *>(p_data.get_ptr());
		const char * end = ptr + p_data.get_size();
		const t_size key_len = strlen(p_key);
		while (ptr < end)
		{
			const char * line_end = std::find(ptr, end, '\n');
			const char * colon = std::find(ptr, line_end, ':');
			if (colon != line_end && t_size(colon - ptr) == key_len && !_strnicmp(ptr, p_key, key_len))
			{
				p_out.set_string(colon + 1, line_end - colon - 1);
				trim(p_out);
				return true;
			}
			ptr = line_end == end ? end : line_end + 1;
		}
		return false;
	}

	bool is_hex_string(const char * p_str, t_size length)
	{
		if (strlen(p_str) != length)
			return false;
		for (t_size i = 0; i < length; i++)
			if (!isxdigit(static_cast<unsigned char>(p_str[i])))
				return false;
		return true;
	}

	void parse_sysinfo(const pfc::array_t<t_uint8> & p_data, sysinfo_t & p_out)
	{
		g_get_device_info_from_sysinfo(p_data.get_ptr(), p_data.get_size(), p_out.info);
		get_sysinfo_value(p_data, "ModelNumStr", p_out.model_number);

		pfc::string8 guid;
		if (get_sysinfo_value(p_data, "FirewireGuid", guid))
		{
			const char * ptr = guid.get_ptr();
			if (!_strnicmp(ptr, "0x", 2))
				ptr += 2;
			// The device XML has the same value as 16 upper-case hex digits.
			if (is_hex_string(ptr, 16))
				for (t_size i = 0; i < 16; i++)
					p_out.firewire_guid.add_byte(static_cast<char>(toupper(static_cast<unsigned char>(ptr[i]))));
		}

		pfc::string8 build;
		if (get_sysinfo_value(p_data, "visibleBuildID", build))
		{
			// e.g. "0x01128000 (1.1.2)"
			t_size open = build.find_first('('), close = build.find_last(')');
			if (open != pfc_infinite && close != pfc_infinite && close > open)
				p_out.visible_build.set_string(build.get_ptr() + open + 1, close - open - 1);
		}
	}

	const model_entry_t * find_model(const char * p_model_number)
	{
		// As libgpod: ModelNumStr is e.g. "MA002" or "xA002"; a leading letter
		// is a prefix and the rest is the model number.
		const char * number = p_model_number;
		if (isalpha(static_cast<unsigned char>(*number)))
			number++;
		for (auto&& entry : g_models)
			if (!strcmp(entry.number, number))
				return &entry;
		return nullptr;
	}

	void get_model_display_name(const model_entry_t & p_entry, pfc::string8 & p_out)
	{
		ipod_models::ipod_model model;
		model.model = p_entry.generation;
		model.submodel = p_entry.submodel;
		g_get_model_string(model, p_out);
		p_out << " (" << p_entry.capacity_gb << " GB)";
	}

	pfc::string8 drive_name(char drive)
	{
		pfc::string8 ret;
		ret.add_byte(drive);
		ret << ":";
		return ret;
	}

	std::wstring get_drive_path(char drive, const wchar_t * p_path = L"")
	{
		std::wstring ret = L"A:\\";
		ret[0] = static_cast<wchar_t>(drive);
		ret += p_path;
		return ret;
	}

	pfc::string8 get_unix_path(char drive)
	{
		static const auto wine_get_unix_file_name = []() -> wine_get_unix_file_name_t {
			HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
			return kernel32 ? reinterpret_cast<wine_get_unix_file_name_t>(GetProcAddress(kernel32, "wine_get_unix_file_name")) : nullptr;
		}();

		pfc::string8 ret;
		if (!wine_get_unix_file_name)
			return ret;

		char * name = wine_get_unix_file_name(get_drive_path(drive).c_str());
		if (name)
		{
			ret = name;
			HeapFree(GetProcessHeap(), 0, name);
		}
		while (ret.get_length() > 1 && ret[ret.get_length() - 1] == '/')
			ret.truncate(ret.get_length() - 1);
		return ret;
	}

	bool file_exists(char drive, const WCHAR * p_path)
	{
		const DWORD attributes = GetFileAttributesW(get_drive_path(drive, p_path).c_str());
		return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
	}

	void read_file(char drive, const char * p_path, t_size max_size, pfc::array_t<t_uint8> & p_out, abort_callback & p_abort)
	{
		pfc::string8 path;
		path << "file://";
		path.add_byte(drive);
		path << ":\\" << p_path;

		service_ptr_t<file> p_file;
		filesystem::g_open_read(p_file, path, p_abort);
		const t_filesize size = p_file->get_size_ex(p_abort);
		if (size == filesize_invalid || size > max_size)
			throw pfc::exception(pfc::string8() << p_path << " has an unexpected size");
		p_out.set_size(static_cast<t_size>(size));
		p_file->read_object(p_out.get_ptr(), p_out.get_size(), p_abort);
	}

	void format_artwork_formats(const pfc::list_t<artwork_format_t> & p_formats, pfc::string8 & p_out)
	{
		if (!p_formats.get_count())
			p_out << "none";
		for (t_size i = 0, count = p_formats.get_count(); i < count; i++)
		{
			const artwork_format_t & fmt = p_formats[i];
			if (i)
				p_out << ", ";
			p_out << fmt.m_format_id << " (" << fmt.m_render_width << "x" << fmt.m_render_height << ", " << fmt.get_size() << " bytes)";
		}
	}

	// Uses iPod_Control\Device\SysInfoExtended if it's the device XML of this
	// iPod (e.g. written by libgpod's ipod-read-sysinfo-extended or udev
	// helper), as it has the same content as the SCSI inquiry used on Windows.
	bool get_sysinfo_extended_xml(char drive, const sysinfo_t & p_sysinfo, const model_entry_t & p_model, pfc::string8 & p_out, pfc::string8 & p_reason, abort_callback & p_abort)
	{
		if (!file_exists(drive, L"iPod_Control\\Device\\SysInfoExtended"))
		{
			p_reason = "no iPod_Control\\Device\\SysInfoExtended";
			return false;
		}

		try
		{
			pfc::array_t<t_uint8> data;
			read_file(drive, "iPod_Control\\Device\\SysInfoExtended", 1024 * 1024, data, p_abort);
			pfc::string8 xml(reinterpret_cast<const char *>(data.get_ptr()), data.get_size());

			cfobject::object_t::ptr_t root;
			g_get_plist_cfobject(xml, root);
			if (!root.is_valid())
				throw exception_io_unsupported_format();

			t_uint32 family_id = 0;
			pfc::string8 firewire_guid, visible_build;
			const bool family_valid = root->m_dictionary.get_child(L"FamilyID", family_id);
			root->m_dictionary.get_child(L"FireWireGUID", firewire_guid);
			root->m_dictionary.get_child(L"VisibleBuildID", visible_build);

			if (!family_valid || family_id != p_model.family_id)
			{
				p_reason << "iPod_Control\\Device\\SysInfoExtended ignored: FamilyID is " << (family_valid ? pfc::format_uint(family_id).get_ptr() : "missing") << ", expected " << p_model.family_id;
				return false;
			}
			if (p_sysinfo.firewire_guid.is_empty() || stricmp_utf8(firewire_guid, p_sysinfo.firewire_guid))
			{
				p_reason << "iPod_Control\\Device\\SysInfoExtended ignored: its FireWireGUID (" << firewire_guid << ") doesn't match SysInfo (" << p_sysinfo.firewire_guid << ")";
				return false;
			}
			if (!p_sysinfo.visible_build.is_empty() && !visible_build.is_empty() && stricmp_utf8(visible_build, p_sysinfo.visible_build))
			{
				p_reason << "iPod_Control\\Device\\SysInfoExtended ignored: it is for software version " << visible_build << ", but SysInfo reports " << p_sysinfo.visible_build;
				return false;
			}

			p_out = xml;
			return true;
		}
		catch (std::exception const & ex)
		{
			p_reason << "iPod_Control\\Device\\SysInfoExtended ignored: " << ex.what();
			return false;
		}
	}

	void add_device(char drive, const pfc::string8 & p_unix_path, abort_callback & p_abort)
	{
		pfc::string8 location;
		location.add_byte(drive);
		location << ":";
		if (!p_unix_path.is_empty())
			location << " (" << p_unix_path << ")";

		pfc::array_t<t_uint8> sysinfo_data;
		try
		{
			read_file(drive, "iPod_Control\\Device\\SysInfo", 64 * 1024, sysinfo_data, p_abort);
		}
		catch (std::exception const & ex)
		{
			console::formatter() << "iPod manager: Wine: Found iPod_Control on " << location << ", but couldn't read iPod_Control\\Device\\SysInfo (" << ex.what() << "). The iPod model can't be identified, so this drive won't be used.";
			return;
		}

		sysinfo_t sysinfo;
		parse_sysinfo(sysinfo_data, sysinfo);

		if (sysinfo.model_number.is_empty())
		{
			console::formatter() << "iPod manager: Wine: Found iPod_Control on " << location << ", but iPod_Control\\Device\\SysInfo has no ModelNumStr. The iPod model can't be identified, so this drive won't be used.";
			return;
		}

		const model_entry_t * model = find_model(sysinfo.model_number);
		if (!model)
		{
			console::formatter() << "iPod manager: Wine: Found iPod_Control on " << location << " with ModelNumStr \"" << sysinfo.model_number << "\", which isn't a supported model number. Under Wine, only iPod 5G and 5.5G models can be identified, so this drive won't be used.";
			return;
		}

		if (!sysinfo.firewire_guid.is_empty())
		{
			pfc::list_t<ipod_device_ptr_t> existing;
			g_drive_manager.get_drives(existing);
			for (t_size i = 0, count = existing.get_count(); i < count; i++)
			{
				if (!existing[i]->mobile && !stricmp_utf8(existing[i]->m_device_properties.m_FireWireGUID, sysinfo.firewire_guid))
				{
					console::formatter() << "iPod manager: Wine: Ignoring drive " << location << ", it has the same iPod (FireWire GUID " << sysinfo.firewire_guid << ") as " << drive_name(existing[i]->drive);
					return;
				}
			}
		}

		console::formatter() << "iPod manager: Wine detected - found " << model->name << " (" << sysinfo.model_number << ") at " << drive_name(drive) << " via iPod_Control (no USB device information available)";

		pfc::string8 xml, source, reason;
		if (get_sysinfo_extended_xml(drive, sysinfo, *model, xml, reason, p_abort))
			source = "iPod_Control\\Device\\SysInfoExtended (device XML)";
		else
		{
			get_video_builtin_xml(sysinfo.firewire_guid, xml);
			source << "built-in " << model->name << " defaults (" << reason << ")";
		}

		pfc::string8 instance_path;
		instance_path << "WINE\\IPOD_CONTROL\\";
		if (!sysinfo.firewire_guid.is_empty())
			instance_path << sysinfo.firewire_guid;
		else
			instance_path.add_byte(drive);

		ipod_device_ptr_t device = new ipod_device_t(drive, model->model, false, pfc::stringcvt::string_wide_from_utf8(instance_path), L"", L"", NULL, device_properties_t());

		try
		{
			g_get_artwork_info(xml, device->m_device_properties);
		}
		catch (std::exception const & ex)
		{
			console::formatter() << "iPod manager: Wine: Failed to read device properties for " << drive_name(drive) << " - " << ex.what() << ". The iPod won't be used.";
			return;
		}

		{
			pfc::string8 formats;
			format_artwork_formats(device->m_device_properties.m_artwork_formats, formats);
			console::formatter() << "iPod manager: Wine: Device properties for " << drive_name(drive) << " from " << source << "; artwork formats: " << formats;
		}

		{
			insync(g_records_sync);
			device_record_t & record = g_records[drive];
			record.unix_path = p_unix_path;
			record.properties_source = source;
			record.model = model;
		}

		g_drive_manager.add_drive(device, p_abort);
	}

	bool is_ipod_drive(char drive)
	{
		return file_exists(drive, L"iPod_Control\\iTunes\\iTunesDB") || file_exists(drive, L"iPod_Control\\Device\\SysInfo");
	}

	struct candidate_t
	{
		char drive{};
		pfc::string8 unix_path;
	};

	// Prefers letters other than C:, then the first letter.
	bool is_preferred_over(const candidate_t & p_a, const candidate_t & p_b)
	{
		if ((p_a.drive == 'C') != (p_b.drive == 'C'))
			return p_b.drive == 'C';
		return p_a.drive < p_b.drive;
	}
}

bool is_wine()
{
	static const bool is_wine = get_wine_get_version() != nullptr;
	return is_wine;
}

void scan_drives(DWORD mask, abort_callback * p_abort)
{
	if (!is_wine() || !mask)
		return;

	abort_callback & abort = p_abort ? *p_abort : static_cast<abort_callback &>(fb2k::noAbort);

	static bool g_noted;
	if (!g_noted)
	{
		g_noted = true;
		wine_get_version_t wine_get_version = get_wine_get_version();
		console::formatter() << "iPod manager: Running under Wine " << (wine_get_version ? wine_get_version() : "") << ". USB device information isn't available, so drives with iPod_Control will be checked for iPods.";
	}

	pfc::list_t<ipod_device_ptr_t> existing;
	g_drive_manager.get_drives(existing);

	std::vector<candidate_t> candidates;
	for (char drive = 'A'; drive <= 'Z'; drive++)
	{
		if (!(mask & (1u << (drive - 'A'))))
			continue;

		bool already_added = false;
		for (t_size i = 0, count = existing.get_count(); i < count; i++)
			if (!existing[i]->mobile && existing[i]->drive == drive)
				already_added = true;
		if (already_added)
			continue;

		const UINT type = GetDriveTypeW(get_drive_path(drive).c_str());
		if ((type != DRIVE_REMOVABLE && type != DRIVE_FIXED) || !is_ipod_drive(drive))
			continue;

		candidate_t candidate;
		candidate.drive = drive;
		candidate.unix_path = get_unix_path(drive);
		candidates.push_back(candidate);
	}

	std::vector<candidate_t> unique_candidates;
	for (auto&& candidate : candidates)
	{
		bool is_duplicate = false;
		if (!candidate.unix_path.is_empty())
		{
			for (t_size i = 0, count = existing.get_count(); i < count && !is_duplicate; i++)
			{
				if (!existing[i]->mobile && get_unix_path(existing[i]->drive) == candidate.unix_path)
				{
					console::formatter() << "iPod manager: Wine: Ignoring drive " << drive_name(candidate.drive) << " (" << candidate.unix_path << "), it's the same location as the iPod at " << drive_name(existing[i]->drive);
					is_duplicate = true;
				}
			}
			for (auto&& other : candidates)
			{
				if (!is_duplicate && &other != &candidate && other.unix_path == candidate.unix_path && is_preferred_over(other, candidate))
				{
					console::formatter() << "iPod manager: Wine: Ignoring drive " << drive_name(candidate.drive) << " (" << candidate.unix_path << "), it's the same location as drive " << drive_name(other.drive);
					is_duplicate = true;
				}
			}
		}
		if (!is_duplicate)
			unique_candidates.push_back(candidate);
	}

	std::sort(unique_candidates.begin(), unique_candidates.end(), is_preferred_over);
	for (auto&& candidate : unique_candidates)
	{
		try
		{
			add_device(candidate.drive, candidate.unix_path, abort);
		}
		catch (exception_aborted const &)
		{
			throw;
		}
		catch (std::exception const & ex)
		{
			console::formatter() << "iPod manager: Wine: Error checking drive " << drive_name(candidate.drive) << " for an iPod - " << ex.what();
		}
	}
}

void get_device_xml(ipod_device_ptr_ref_t p_ipod, pfc::string8 & p_out)
{
	device_record_t record;
	{
		insync(g_records_sync);
		auto iter = g_records.find(p_ipod->drive);
		if (iter != g_records.end())
			record = iter->second;
	}

	if (record.model)
	{
		pfc::array_t<t_uint8> sysinfo_data;
		read_file(p_ipod->drive, "iPod_Control\\Device\\SysInfo", 64 * 1024, sysinfo_data, fb2k::noAbort);
		sysinfo_t sysinfo;
		parse_sysinfo(sysinfo_data, sysinfo);

		pfc::string8 reason;
		if (get_sysinfo_extended_xml(p_ipod->drive, sysinfo, *record.model, p_out, reason, fb2k::noAbort))
			return;
		throw pfc::exception(pfc::string8() << "The device XML (SCSI inquiry) isn't available under Wine. Device properties are from " << record.properties_source << ".");
	}
	throw pfc::exception("The device XML (SCSI inquiry) isn't available under Wine.");
}

void get_properties_string(ipod_device_ptr_ref_t p_ipod, pfc::string8 & p_out)
{
	device_record_t record;
	{
		insync(g_records_sync);
		auto iter = g_records.find(p_ipod->drive);
		if (iter != g_records.end())
			record = iter->second;
	}

	sysinfo_t sysinfo;
	try
	{
		pfc::array_t<t_uint8> sysinfo_data;
		g_get_sysinfo(p_ipod, sysinfo_data, fb2k::noAbort);
		parse_sysinfo(sysinfo_data, sysinfo);
	}
	catch (std::exception const & ex)
	{
		p_out << "Failed to read SysInfo: " << ex.what() << "\r\n";
	}

	const model_entry_t * model = sysinfo.model_number.is_empty() ? nullptr : find_model(sysinfo.model_number);
	pfc::string8 model_name = "Unknown";
	if (model)
		get_model_display_name(*model, model_name);

	p_out << "Model: " << model_name << "\r\n"
		<< "Model Number: " << sysinfo.model_number << "\r\n"
		<< "Serial Number: " << sysinfo.info.serial << "\r\n"
		<< "Software Version: " << sysinfo.visible_build << "\r\n"
		<< "FireWire GUID: " << sysinfo.firewire_guid << "\r\n\r\n";

	p_out << "Running under Wine. The iPod was identified from iPod_Control\\Device\\SysInfo on drive " << drive_name(p_ipod->drive);
	if (!record.unix_path.is_empty())
		p_out << " (" << record.unix_path << ")";
	p_out << ". USB and SCSI device information isn't available under Wine.\r\n";

	if (!record.properties_source.is_empty())
		p_out << "Device properties source: " << record.properties_source << "\r\n";

	pfc::string8 formats, chapter_formats;
	format_artwork_formats(p_ipod->m_device_properties.m_artwork_formats, formats);
	format_artwork_formats(p_ipod->m_device_properties.m_chapter_artwork_formats, chapter_formats);
	p_out << "Artwork formats: " << formats << "\r\n"
		<< "Chapter artwork formats: " << chapter_formats << "\r\n"
		<< "Database version: " << p_ipod->m_device_properties.m_db_version;
}

void show_eject_message(ipod_device_ptr_cref_t p_ipod)
{
	pfc::string8 unix_path = get_unix_path(p_ipod->drive);

	pfc::string8 msg;
	msg << "foobar2000 is running under Wine, which can't eject USB devices.\r\n\r\n"
		"To safely remove your iPod:\r\n\r\n"
		"1. Wait until no iPod manager operation is in progress, then close foobar2000.\r\n\r\n"
		"2. Unmount the iPod in Linux, for example using the eject button in your file manager, or by running:\r\n\r\n"
		"udisksctl unmount -b /dev/sdX2\r\n"
		"udisksctl power-off -b /dev/sdX\r\n\r\n"
		"(replace /dev/sdX2 and /dev/sdX with the iPod's partition and disk, shown by 'lsblk')\r\n\r\n"
		"3. Disconnect the iPod when it says it's OK to disconnect.";
	if (!unix_path.is_empty())
		msg << "\r\n\r\nThe iPod (drive " << drive_name(p_ipod->drive) << ") is mounted at: " << unix_path;

	fbh::show_info_box_threadsafe("Eject iPod", msg);
}

bool filter_mobile_device_support(bool enabled)
{
	if (enabled && is_wine())
	{
		console::formatter() << "iPod manager: Apple Mobile Device Support (iPod touch, iPhone and iPad) isn't supported under Wine and won't be loaded.";
		return false;
	}
	return enabled;
}
}
