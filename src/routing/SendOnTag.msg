import inet.common.TagBase;
import core.ISLDirection;

namespace flora::routing;

class SendOnTag extends inet::TagBase
{
    flora::core::isldirection::ISLDirection dir;
}