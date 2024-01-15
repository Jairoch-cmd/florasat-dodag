#include <routing_old/dtn/utils/Subject.h>

namespace florasat {
namespace routing {

Subject::Subject()
{
}

Subject::~Subject()
{
}

void Subject::addObserver(Observer * o)
{
	observerList_.push_front(o);
}

void Subject::removeObserver(Observer * o)
{
	observerList_.remove(o);
}


void Subject::notify()
{
	for( forward_list<Observer *>::iterator it = observerList_.begin(); it != observerList_.end(); it++)
		(*it)->update();
}

} // namespace routing
} // namespace florasat
