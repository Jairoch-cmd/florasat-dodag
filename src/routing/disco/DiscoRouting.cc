/*
 * DiscoRouting.cc
 *
 * Created on: Jun 11, 2023
 *     Author: Robin Ohs
 */

#include "DiscoRouting.h"

namespace flora {
namespace routing {
namespace disco {

Define_Module(DiscoRouting);

void DiscoRouting::preparePacket(inet::Packet* pkt) {
    Enter_Method("preparePacket");

    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();
    int dstGs = cstHeader->getDstGs();
    int dstSatId = cstHeader->getDstSat();

    double raanDelta = topologyControl->getRaanDelta();
    double phaseDiff = topologyControl->getPhaseDiff();
    double phaseOffset = topologyControl->getPhaseOffset();

    // get src sat related data
    auto srcAsc = sat->isAscending();

    auto dstSat = topologyControl->getSatellite(dstSatId);
    auto minHops = core::minHops(sat->getMnAnomaly(), sat->getRAAN(), dstSat->getMnAnomaly(), dstSat->getRAAN(), raanDelta, phaseDiff, phaseOffset);

    // get next hop id
    std::vector<int> path;
    if (srcAsc == dstSat->isAscending()) {
        path = discoRouteA2A(minHops, dstSatId);
    } else {
        path = discoRouteA2D(minHops, dstSatId);
    }

    auto header = makeShared<DiscoHeader>();
    header->setDstGs(dstGs);
    header->setChunkLength(B(20));
    if (satId == dstSatId) {
        header->setRouteArraySize(0);
    } else {
        int pathLength = path.size();
        header->setRouteArraySize(pathLength - 1);
        for (size_t i = 1; i < pathLength; i++) {
            EV << "Set " << i - 1 << " to " << path[i] << endl;
            header->setRoute(i - 1, path[i]);
        }
    }
    pkt->insertAtFront(header);
}

void DiscoRouting::handlePacket(inet::Packet* pkt) {
    Enter_Method("handlePacket");

    auto header = pkt->removeAtFront<DiscoHeader>();
    int dstGs = header->getDstGs();

    // check if connected to destination groundstation
    if (getGroundlinkIndex(satId, dstGs) != -1) {
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
        return;
    }

    int pathLength = header->getRouteArraySize();
    std::vector<int> path;
    for (size_t i = 0; i < pathLength; i++) {
        path.emplace_back(header->getRoute(i));
    }

    int hop = header->getHop();
    header->setHop(hop + 1);
    int hops = header->getRouteArraySize();
    if (hop >= hops) {
        EV << satId << " reached max hops " << hop << endl;
        EV << "Path is: ";
        for (size_t i = 0; i < header->getRouteArraySize(); i++) {
            if (i == 0) {
                EV << header->getRoute(i);
            } else {
                EV << "," << header->getRoute(i);
            }
        }
        EV << endl;
        sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
        return;
    }

    int nextSatId = header->getRoute(hop);

    // forward to next hop
    ISLDirection dir;
    if (sat->getLeftSatId() == nextSatId) {
        dir = ISLDirection::LEFT;
    } else if (sat->getUpSatId() == nextSatId) {
        dir = ISLDirection::UP;
    } else if (sat->getRightSatId() == nextSatId) {
        dir = ISLDirection::RIGHT;
    } else if (sat->getDownSatId() == nextSatId) {
        dir = ISLDirection::DOWN;
    } else {
        error("Path not found; This should not be reachable! %d could not find next hop %d!", satId, nextSatId);
    }
    pkt->insertAtFront(header);
    sender->sendMessage(pkt, dir, false);
}

std::vector<int> DiscoRouting::discoRouteA2A(const core::MinHopsRes& minHops, int dst) {
    auto dstSat = topologyControl->getSatellite(dst);

    auto satsPerPlane = topologyControl->getSatsPerPlane();
    auto numPlanes = topologyControl->getPlaneCount();
    auto interPlaneSpacing = topologyControl->getInterPlaneSpacing();

    std::deque<int> route_s{satId};
    std::deque<int> route_t{dst};

    // (o, i) -> i-th sat in plane o

    int i_p = sat->getPlane();
    int i_n = sat->getNumberInPlane();
    int j_p = dstSat->getPlane();
    int j_n = dstSat->getNumberInPlane();

    for (size_t time = 0; time < minHops.hHorizontal; time++) {
        int i_p_tmp;
        int j_p_tmp;
        int i_n_tmp = i_n;
        int j_n_tmp = j_n;
        switch (minHops.dir) {
            case core::SendDirection::LEFT_UP:
            case core::SendDirection::LEFT_DOWN: {
                i_p_tmp = core::fpmod(i_p - 1, numPlanes);
                j_p_tmp = core::fpmod(j_p + 1, numPlanes);
                // care for inter plane spacing between last and first plane and vice versa
                if (i_p == 0) {
                    i_n_tmp = core::fpmod(i_n_tmp - interPlaneSpacing, satsPerPlane);
                }
                if (j_p == numPlanes - 1) {
                    j_n_tmp = core::fpmod(j_n_tmp + interPlaneSpacing, satsPerPlane);
                }
            } break;
            case core::SendDirection::RIGHT_UP:
            case core::SendDirection::RIGHT_DOWN: {
                i_p_tmp = core::fpmod(i_p + 1, numPlanes);
                j_p_tmp = core::fpmod(j_p - 1, numPlanes);
                // care for inter plane spacing between last and first plane and vice versa
                if (i_p == numPlanes - 1) {
                    i_n_tmp = core::fpmod(i_n_tmp + interPlaneSpacing, satsPerPlane);
                }
                if (j_p == 0) {
                    j_n_tmp = core::fpmod(j_n_tmp - interPlaneSpacing, satsPerPlane);
                }
            } break;
        }
        int next_sat_s = topologyControl->calculateSatelliteId(i_p_tmp, i_n_tmp);
        int next_sat_t = topologyControl->calculateSatelliteId(j_p_tmp, j_n_tmp);
        // std::cout << "S: Check S(" << i_p << "," << i_n << ";" << topologyControl->calculateSatelliteId(i_p, i_n) << ") + S(" << i_p_tmp << "," << i_n_tmp << ";" << next_sat_s << ")" << endl;
        // std::cout << "T: Check S(" << j_p << "," << j_n << ";" << topologyControl->calculateSatelliteId(j_p, j_n) << ") + S(" << j_p_tmp << "," << j_n_tmp << ";" << next_sat_t << ")" << endl;
        double reward_s = abs(topologyControl->findSatByPlaneAndNumberInPlane(i_p, i_n)->getLatitude() + topologyControl->getSatellite(next_sat_s)->getLatitude());
        double reward_t = abs(topologyControl->findSatByPlaneAndNumberInPlane(j_p, j_n)->getLatitude() + topologyControl->getSatellite(next_sat_t)->getLatitude());
        // std::cout << "Reward S: " << reward_s << endl;
        // std::cout << "Reward T: " << reward_t << endl;
        if (reward_s < reward_t) {
            route_t.push_front(next_sat_t);
            j_p = j_p_tmp;
            j_n = j_n_tmp;
        } else {
            route_s.push_back(next_sat_s);
            i_p = i_p_tmp;
            i_n = i_n_tmp;
        }
    }

    VALIDATE(i_p == j_p);

    // std::cout << "Start: " << topologyControl->calculateSatelliteId(i_p, i_n) << " in plane" << endl;

    if (minHops.hVertical == 0) {
        route_t.pop_front();
    } else {
        int numInPlane = i_n;
        for (size_t i = 1; i < minHops.hVertical; i++) {
            switch (minHops.dir) {
                case core::SendDirection::RIGHT_UP:
                case core::SendDirection::LEFT_UP: {
                    numInPlane += 1;
                } break;
                case core::SendDirection::RIGHT_DOWN:
                case core::SendDirection::LEFT_DOWN: {
                    numInPlane -= 1;
                } break;
            }
            numInPlane = core::fpmod(numInPlane, satsPerPlane);
            // std::cout << topologyControl->calculateSatelliteId(i_p, numInPlane) << " in plane" << endl;
            route_s.push_back(topologyControl->calculateSatelliteId(i_p, numInPlane));
        }
    }

    std::vector<int> v;

    v.insert(v.begin(), route_s.begin(), route_s.end());
    v.insert(v.end(), route_t.begin(), route_t.end());

    // if (dst == 76) {
    //     std::cout << "A2A Route: " << flora::core::utils::vector::toString(v.begin(), v.end()) << endl;
    // }

    return v;
}

std::vector<int> DiscoRouting::discoRouteA2D(const core::MinHopsRes& minHops, int dst) {
    // if (satId == 6 && dst == 253) {
    //     ;
    // }

    auto satsPerPlane = topologyControl->getSatsPerPlane();
    auto numPlanes = topologyControl->getPlaneCount();
    auto interPlaneSpacing = topologyControl->getInterPlaneSpacing();

    auto dstSat = topologyControl->getSatellite(dst);

    std::deque<int> route_s{satId};
    std::deque<int> route_t{dst};

    int i_p = sat->getPlane();
    int i_n = sat->getNumberInPlane();
    int j_p = dstSat->getPlane();
    int j_n = dstSat->getNumberInPlane();

    // std::cout << "i_p" << i_p << ";" << "i_n" << i_n << ";" << endl;
    // std::cout << "j_p" << j_p << ";" << "j_n" << j_n << ";" << endl;

    for (size_t time = 0; time < minHops.hVertical; time++) {
        int i_n_tmp;
        int j_n_tmp;
        switch (minHops.dir) {
            case core::SendDirection::LEFT_UP:
            case core::SendDirection::RIGHT_UP: {
                i_n_tmp = core::fpmod(i_n + 1, satsPerPlane);
                j_n_tmp = core::fpmod(j_n - 1, satsPerPlane);
            } break;
            case core::SendDirection::LEFT_DOWN:
            case core::SendDirection::RIGHT_DOWN: {
                i_n_tmp = core::fpmod(i_n - 1, satsPerPlane);
                j_n_tmp = core::fpmod(j_n + 1, satsPerPlane);
            } break;
        }
        int next_sat_s = topologyControl->calculateSatelliteId(i_p, i_n_tmp);
        int next_sat_t = topologyControl->calculateSatelliteId(j_p, j_n_tmp);
        double reward_s = abs(topologyControl->findSatByPlaneAndNumberInPlane(i_p, i_n)->getLatitude() + topologyControl->getSatellite(next_sat_s)->getLatitude());
        double reward_t = abs(topologyControl->findSatByPlaneAndNumberInPlane(j_p, j_n)->getLatitude() + topologyControl->getSatellite(next_sat_t)->getLatitude());
        // std::cout << "S: Check S(" << i_p << "," << i_n << ";" << topologyControl->calculateSatelliteId(i_p, i_n) << ") -> S(" << i_p << "," << i_n_tmp << ";" << next_sat_s << "): Reward = " << reward_s << endl;
        // std::cout << "T: Check S(" << j_p << "," << j_n << ";" << topologyControl->calculateSatelliteId(j_p, j_n) << ") -> S(" << j_p << "," << j_n_tmp << ";" << next_sat_t << "): Reward = " << reward_t << endl;
        if (reward_s < reward_t) {
            // std::cout << "  -> Select s: S(" << i_p << "," << i_n_tmp << ";" << next_sat_s << ")" << endl;
            route_s.push_back(next_sat_s);
            i_n = i_n_tmp;
        } else {
            // std::cout << "  -> Select t: S(" << j_p << "," << j_n_tmp << ";" << next_sat_t << ")" << endl;
            route_t.push_front(next_sat_t);
            j_n = j_n_tmp;
        }
    }

    // std::cout << "i_p" << i_p << ";" << "i_n" << i_n << ";" << endl;
    // std::cout << "j_p" << j_p << ";" << "j_n" << j_n << ";" << endl;

    // asserts needs to care if its the 0-th plane -> then we need to care about the phaseOffset
    if (minHops.dir == core::SendDirection::LEFT_UP || minHops.dir == core::SendDirection::LEFT_DOWN) {
        int tmp_plane = i_p;
        int tmp_sat_in_plane = i_n;
        for (size_t i = 0; i < minHops.hHorizontal; i++) {
            if (tmp_plane == 0) {
                tmp_sat_in_plane = core::fpmod(tmp_sat_in_plane - interPlaneSpacing, satsPerPlane);
            }
            tmp_plane -= 1;
            if (tmp_plane == -1) {
                tmp_plane = numPlanes - 1;
            }
        }
        VALIDATE(tmp_sat_in_plane == j_n);
    } else {
        int tmp_plane = i_p;
        int tmp_sat_in_plane = i_n;
        for (size_t i = 0; i < minHops.hHorizontal; i++) {
            if (tmp_plane == numPlanes - 1) {
                tmp_sat_in_plane = core::fpmod(tmp_sat_in_plane + interPlaneSpacing, satsPerPlane);
            }
            tmp_plane += 1;
            if (tmp_plane == numPlanes) {
                tmp_plane = 0;
            }
        }
        VALIDATE(tmp_sat_in_plane == j_n);
    }

    // std::cout << "Start: S(" << i_p << "," << i_n << ";" << topologyControl->calculateSatelliteId(i_p, i_n) << ") in plane" << endl;

    if (minHops.hHorizontal == 0) {
        route_t.pop_front();
    } else {
        int plane = i_p;
        for (size_t i = 1; i < minHops.hHorizontal; i++) {
            switch (minHops.dir) {
                case core::SendDirection::LEFT_UP:
                case core::SendDirection::LEFT_DOWN: {
                    // care for inter plane spacing between last and first plane and vice versa
                    if (plane == 0) {
                        i_n = core::fpmod(i_n - interPlaneSpacing, satsPerPlane);
                    }
                    plane -= 1;
                    if (plane == -1) {
                        plane = numPlanes - 1;
                    }
                } break;
                case core::SendDirection::RIGHT_UP:
                case core::SendDirection::RIGHT_DOWN: {
                    // care for inter plane spacing between last and first plane and vice versa
                    if (plane == numPlanes - 1) {
                        i_n = core::fpmod(i_n + interPlaneSpacing, satsPerPlane);
                    }
                    plane += 1;
                    if (plane == numPlanes) {
                        plane = 0;
                    }
                } break;
            }
            plane = core::fpmod(plane, numPlanes);
            // std::cout << "-> S(" << plane << "," << i_n << ";" << topologyControl->calculateSatelliteId(plane, i_n) << ")" << endl;
            route_s.push_back(topologyControl->calculateSatelliteId(plane, i_n));
        }
    }

    std::vector<int> v;

    v.insert(v.begin(), route_s.begin(), route_s.end());
    v.insert(v.end(), route_t.begin(), route_t.end());

    // std::cout << "A2D Route: " << flora::core::utils::vector::toString(v.begin(), v.end()) << endl;

    return v;
}

}  // namespace disco
}  // namespace routing
}  // namespace flora
