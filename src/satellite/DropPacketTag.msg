import inet.common.TagBase;
import inet.common.Simsignals;

import core.ISLDirection;

namespace flora::satellite;

class DropPacketTag extends inet::TagBase
{
    bool silent = false;
    inet::PacketDropReason reason;
}