// PacketTag.ned
// Author: Robin Ohs
// Version: 1.0

import inet.common.TagBase;

namespace flora;

class MetadataTag extends inet::TagBase
{
    unsigned int srcGs;
    unsigned int dstGs;
    unsigned int hops;
}