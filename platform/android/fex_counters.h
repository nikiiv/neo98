// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// The FEX adapter and guest loop share one guest worker per process.
// Sample cumulative counts at report boundaries, across all guest CPUs.
unsigned long long GuestTranslations();
unsigned long long GuestCompileNs();
unsigned long long GuestCacheClears();

#ifdef NEO98_STATE_PROBE
namespace AndroidFex
{
inline unsigned long long invalidations{}, drops{};
}
#endif
