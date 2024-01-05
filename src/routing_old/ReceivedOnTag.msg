import inet.common.TagBase;
import core.ISLDirection;

namespace flora::routing;

class ReceivedOnTag extends inet::TagBase
{
    flora::core::isldirection::ISLDirection dir;
}