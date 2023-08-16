import inet.common.TagBase;
import core.ISLDirection;

namespace flora::satellite;

class SatSendTag extends inet::TagBase
{
    flora::core::isldirection::ISLDirection dir;
    int gsId = -1;
}