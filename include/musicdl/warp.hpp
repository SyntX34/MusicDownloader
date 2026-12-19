#pragma once

#include "musicdl/types.hpp"

namespace musicdl {

class WarpDetector {
public:
    /* Queries local warp-cli (if present), Cloudflare trace, IPv4/IPv6, and GeoIP without changing network config. */
    static NetworkInfo InspectNetwork();
};

} /* namespace musicdl */
