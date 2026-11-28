#pragma once

// Fallback iPod detection for foobar2000 running under Wine.
//
// Under Wine, SetupAPI/CM_* don't report the iPod's USB device and SCSI
// pass-through isn't available, so the normal detection in ipod_manager.cpp
// finds nothing. This finds iPods by looking for iPod_Control on the drives
// Wine provides, and identifies the model from iPod_Control\Device\SysInfo.
//
// None of this code runs when not under Wine (is_wine() returns false).

namespace wine_support
{
	bool is_wine();

	// Scans the drives in mask that the normal detection didn't identify, and
	// adds any iPods found to g_drive_manager.
	void scan_drives(DWORD mask, abort_callback * p_abort);

	// Replacement for the SCSI inquiry/iGSC device XML. Returns the contents of
	// iPod_Control\Device\SysInfoExtended if it matches the device, and throws
	// otherwise.
	void get_device_xml(ipod_device_ptr_ref_t p_ipod, pfc::string8 & p_out);

	// Text for File > iPod > Properties.
	void get_properties_string(ipod_device_ptr_ref_t p_ipod, pfc::string8 & p_out);

	// Shown instead of ejecting the device.
	void show_eject_message(ipod_device_ptr_cref_t p_ipod);

	// Returns false (and prints a console note) if Apple Mobile Device Support
	// is enabled but running under Wine.
	bool filter_mobile_device_support(bool enabled);
}
