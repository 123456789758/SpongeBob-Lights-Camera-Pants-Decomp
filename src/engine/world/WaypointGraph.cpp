// The file name is made up (the original's isn't known).
// The waypoints things find their way along: setup from the level's data, finding one by position
// or name, an A* search, and a queue of paths, a few found each frame. The names are made up.
#include "engine/world/WaypointGraph.h"
#include "engine/world/World.h"
#include <math.h>

// 0x80062440
WaypointGraph::WaypointGraph(World* a_world) : m_nameTable(0x40), m_pathPool(0x10) {
    m_world = a_world;
    m_pointCount = 0;
    m_points = 0;
    m_searchStates = 0;
    m_links = 0;
    m_linkCosts = 0;
}

// 0x800624F0
WaypointGraph::~WaypointGraph() {
    MemFree(m_searchStates);
}

// 0x800625B0
bool WaypointGraph::Init(void* a_data) {
    WaypointData* data = (WaypointData*)a_data;
    m_sectorCount = data->m_sectorCount;
    m_pointCount = data->m_pointCount;
    m_nameCount = data->m_nameCount;
    m_sectors = data->m_sectors;
    m_points = data->m_points;
    m_names = data->m_names;
    m_links = data->m_links;
    m_linkCosts = data->m_linkCosts;
    m_searchStates = (WaypointSearchState*)MemAlloc(m_pointCount * sizeof(WaypointSearchState), 0);
    for (unsigned int i = 0; i < m_pointCount; i++) {
        m_searchStates[i].m_usable = true;
        m_searchStates[i].m_zone = m_world->FindZone(m_points[i].m_zoneName);
    }
    for (unsigned int i = 0; i < m_nameCount; i++) {
        int id = (m_names[i].m_sector << 16) + m_names[i].m_point;
        m_nameTable.Add(m_names[i].m_name, id);
    }
    return true;
}

// 0x800626D4
int WaypointGraph::FindNearestWaypoint(const Vector3* a_position, Zone* a_zone, unsigned int a_sector,
                                       bool a_usedOnly) const {
    float bestDist = 3.4028235e38f;
    int best = -1;
    const WaypointSector* sector;
    unsigned int j;
    unsigned int first;
    unsigned int count;
    unsigned int end = m_sectorCount;
    unsigned int sectorIndex = 0;
    if (a_sector != -1) {
        end = a_sector >> 16;
        a_usedOnly = false;
        //! @bug: the range ends where it starts, so nothing is searched when a sector is given. Nothing
        //! uses this: every caller passes no sector (-1)
        sectorIndex = end;
#if FIX_BUGS
        end++;  // the one sector
#endif
    }
    for (; sectorIndex < end; sectorIndex++) {
        sector = &m_sectors[sectorIndex];
        if (sector->m_used || !a_usedOnly) {
            first = sector->m_firstPoint;
            count = sector->m_pointCount;
            for (j = 0; j < count; j++) {
                if ((a_zone == 0 || m_searchStates[first + j].m_zone == a_zone) &&
                    m_searchStates[first + j].m_usable) {
                    const Waypoint* point = &m_points[first + j];
                    float distance = Vector3(point->x - a_position->x,
                                             point->y - a_position->y,
                                             point->z - a_position->z)
                                         .LengthSquared();
                    if (distance < bestDist) {
                        best = (sectorIndex << 16) + first + j;
                        bestDist = distance;
                    }
                }
            }
        }
    }
    return best;
}

// 0x80062820
int WaypointGraph::FindWaypoint(const char* a_name) {
    int* id = m_nameTable.Find(a_name);
    if (id != 0) {
        return *id;
    }
    return -1;
}

// The search's estimate: the distance along x plus along y
static inline float WaypointDistance(const Waypoint* a_from,
                                     const Waypoint* a_to) {
    return fabsf(a_from->x - a_to->x) + fabsf(a_from->y - a_to->y);
}

static inline void OpenWaypoint(WaypointSearchState* a_info, unsigned short a_parent, float a_cost,
                                float a_estimate) {
    a_info->m_state = WAYPOINT_OPEN;
    a_info->m_parent = a_parent;
    a_info->m_totalCost = a_cost + a_estimate;
    a_info->m_cost = a_cost;
    a_info->m_estimate = a_estimate;
}

// 0x80062860
void WaypointGraph::FindPath(WaypointPath* a_path) {
    unsigned short current;
    unsigned int end;
    unsigned int i;
    unsigned int last;
    unsigned int k;
    unsigned int from;
    unsigned short next;
    Array<unsigned long>* path = new (m_pathPool.Alloc()) Array<unsigned long>;
    path->Resize(0);
    a_path->m_path = path;
    from = a_path->m_from;
    unsigned int to = a_path->m_to;
    if (from == -1 || to == -1 || from >> 16 != to >> 16) {
        return;
    }
    unsigned int sectorIndex = from >> 16;
    if (from == to) {
        path->Add(from);
        return;
    }
    WaypointSector* sector = &m_sectors[sectorIndex];
    unsigned int first = sector->m_firstPoint;
    end = first + sector->m_pointCount;
    for (i = first; i < end; i++) {
        m_searchStates[i].m_state = WAYPOINT_UNSEEN;
    }
    // From here on just the waypoint's index, without the sector
    last = to & 0xFFFF;
    from &= 0xFFFF;
    WaypointSearchState* start = &m_searchStates[from];
    OpenWaypoint(start, 0xFFFF, 0.0f, WaypointDistance(&m_points[from], &m_points[last]));
    m_openList.Resize(0);
    m_openList.Add(from);
    for (;;) {
        if (m_openList.m_size == 0) {
            return;
        }
        unsigned int best = 0;
        float bestCost = m_searchStates[m_openList.m_data[0]].m_totalCost;
        for (i = 1; i < m_openList.m_size; i++) {
            float cost = m_searchStates[m_openList.m_data[i]].m_totalCost;
            if (cost < bestCost) {
                best = i;
                bestCost = cost;
            }
        }
        current = m_openList.m_data[best];
        m_openList.RemoveAt(best);
        m_searchStates[current].m_state = WAYPOINT_CLOSED;
        if (current == last) {
            break;
        }
        for (i = 0; i < m_points[current].m_linkCount; i++) {
            unsigned int link = i + m_points[current].m_firstLink;
            next = m_links[link];
            if (!m_searchStates[next].m_usable) {
                continue;
            }
            float cost = m_searchStates[current].m_cost + m_linkCosts[link];
            if (m_searchStates[next].m_state == WAYPOINT_UNSEEN) {
                OpenWaypoint(&m_searchStates[next], current, cost,
                             WaypointDistance(&m_points[next], &m_points[last]));
                m_openList.Add(next);
            } else if (cost < m_searchStates[next].m_cost) {
                m_searchStates[next].m_parent = current;
                m_searchStates[next].m_cost = cost;
                m_searchStates[next].m_totalCost = cost + m_searchStates[next].m_estimate;
                if (m_searchStates[next].m_state == WAYPOINT_CLOSED) {
                    // Pass the lower cost on to the waypoints reached through it
                    m_reopenList.Resize(0);
                    m_reopenList.Add(next);
                    while (m_reopenList.m_size != 0) {
                        unsigned int top = m_reopenList.m_size - 1;
                        unsigned short changed = m_reopenList.m_data[top];
                        m_reopenList.m_size--;
                        for (k = 0; k < m_points[changed].m_linkCount; k++) {
                            unsigned int changedLink = k + m_points[changed].m_firstLink;
                            unsigned short neighbour = m_links[changedLink];
                            if (m_searchStates[neighbour].m_state != WAYPOINT_UNSEEN) {
                                float newCost =
                                    m_searchStates[changed].m_cost + m_linkCosts[changedLink];
                                if (newCost < m_searchStates[neighbour].m_cost) {
                                    m_searchStates[neighbour].m_parent = changed;
                                    m_searchStates[neighbour].m_cost = newCost;
                                    m_searchStates[neighbour].m_totalCost =
                                        newCost + m_searchStates[neighbour].m_estimate;
                                    m_reopenList.Add(neighbour);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    // Found: the path, followed back from the end
    unsigned int count = 0;
    for (unsigned int index = last; index != 0xFFFF; index = m_searchStates[index].m_parent) {
        count++;
    }
    path->Resize(count);
    for (; last != 0xFFFF; last = m_searchStates[last].m_parent) {
        path->m_data[--count] = (sectorIndex << 16) + last;
    }
}

// 0x80062F18
bool WaypointGraph::Update(float a_dt) {
    WaypointPath* head = (WaypointPath*)&m_queue;
    for (int i = 0; m_queue.m_next != head && i < 2; i++) {
        WaypointPath* path = m_queue.m_next;
        if (path == head) {
            path = 0;
        } else {
            path->m_next->m_prev = path->m_prev;
            path->m_prev->m_next = path->m_next;
            path->m_prev = 0;
            path->m_next = 0;
        }
        FindPath(path);
    }
    return true;
}

// 0x80062FBC
bool WaypointGraph::fn_vt14() {
    return true;
}

// 0x80062FC4
void WaypointGraph::QueuePath(WaypointPath* a_path, bool a_now) {
    if (a_now) {
        FreePath(a_path);
        DequeuePath(a_path);
        FindPath(a_path);
    } else if (a_path->m_next == 0) {
        FreePath(a_path);
        a_path->m_prev = m_queue.m_prev;
        a_path->m_next = (WaypointPath*)&m_queue;
        m_queue.m_prev->m_next = a_path;
        m_queue.m_prev = a_path;
    }
}

// 0x8006304C
void WaypointGraph::DequeuePath(WaypointPath* a_path) {
    if (a_path->m_next == 0) {
        return;
    }
    a_path->m_next->m_prev = a_path->m_prev;
    a_path->m_prev->m_next = a_path->m_next;
    a_path->m_prev = 0;
    a_path->m_next = 0;
}

static inline void DestroyPath(Array<unsigned long>* a_points) {
    if (a_points != 0) {
        a_points->~Array();
    }
}

// 0x8006307C
void WaypointGraph::FreePath(WaypointPath* a_path) {
    if (a_path->m_path != 0) {
        DestroyPath(a_path->m_path);
        m_pathPool.Free(a_path->m_path);
        a_path->m_path = 0;
    }
}
