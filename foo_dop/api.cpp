#include "stdafx.h"

// Fourth component of version no longer used
dop::ipod_manager_control_t::version_data_t g_version = {0, 7, 2, 0};

// Distinguishes this unofficial 64-bit/Wine port from official 0.7.2 builds in the UI only;
// the numeric version above (exposed through the iPod manager SDK) is unchanged.
#define DOP_VERSION_SUFFIX "-x64.1"

/** Declare some information about our component */
DECLARE_COMPONENT_VERSION_COPY("iPod manager",
pfc::string8()
	<< g_version.m_major << "."
	<< g_version.m_minor1 << "."
	<< g_version.m_minor2 << DOP_VERSION_SUFFIX
	,
"compiled: " __DATE__ "\n"
"written by musicmusic\n"
"Copyright (C) 2006-2017\n\n"
"zlib: Copyright (C) 1995-2010 Jean-loup Gailly and Mark Adler"
);

class ipod_manager_control : public dop::ipod_manager_control_t
{
	virtual api_version_t get_api_version() {return dop::ipod_manager_control_t::api_version_current;}
	virtual void get_component_version (dop::ipod_manager_control_t::version_data_t & p_out) { p_out = g_version; }
};

service_factory_single_t<ipod_manager_control> g_ipod_manager_control;