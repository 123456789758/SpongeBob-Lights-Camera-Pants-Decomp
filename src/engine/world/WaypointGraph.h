#ifndef ENGINE_WAYPOINTGRAPH_H
#define ENGINE_WAYPOINTGRAPH_H

// The file name is made up (the original's isn't known).
// The waypoints things find their way along (WaypointGraph.cpp). The names are made up; unknown
// things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IAware.h"
#include "engine/world/NameTable.h"

// A sector of waypoints; paths don't leave it
struct WaypointSector {
    /* 0x00 */ bool m_used;
    /* 0x02 */ unsigned short m_pointCount;
    /* 0x04 */ unsigned short m_firstPoint;
};

// A waypoint
struct Waypoint {
    /* 0x00 */ float x;  // position x, y, z
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0C */ const char* m_zoneName;
    /* 0x10 */ unsigned short m_linkCount;  // number of links
    /* 0x12 */ unsigned short m_firstLink;  // first link
};

// A named waypoint
struct WaypointName {
    /* 0x00 */ const char* m_name;
    /* 0x04 */ unsigned short m_sector;
    /* 0x06 */ unsigned short m_point;
};

// Values of WaypointSearchState::m_state
enum { WAYPOINT_UNSEEN, WAYPOINT_OPEN, WAYPOINT_CLOSED };

// What the search knows of a waypoint
struct WaypointSearchState {
    /* 0x00 */ bool m_usable;
    /* 0x04 */ Zone* m_zone;
    /* 0x08 */ unsigned short m_parent;  // the waypoint it was reached from
    /* 0x0A */ unsigned short m_state;
    /* 0x0C */ float m_totalCost;  // m_cost + m_estimate
    /* 0x10 */ float m_cost;       // from the start
    /* 0x14 */ float m_estimate;   // to the end
};

// The waypoints' data (a level chunk of type 0xA0008)
struct WaypointData {
    /* 0x00 */ unsigned int m_type;
    /* 0x04 */ void* m_next;
    /* 0x08 */ unsigned short m_sectorCount;
    /* 0x0A */ unsigned short m_pointCount;
    /* 0x0C */ unsigned short m_nameCount;
    /* 0x10 */ WaypointSector* m_sectors;
    /* 0x14 */ Waypoint* m_points;
    /* 0x18 */ WaypointName* m_names;
    /* 0x1C */ unsigned short* m_links;
    /* 0x20 */ float* m_linkCosts;
};

// A path: its ends (waypoint ids: sector << 16 | point) and the waypoints found
struct WaypointPath {
    WaypointPath() {
        m_path = 0;
        m_next = m_prev = 0;
        m_from = m_to = -1;
    }

    /* 0x00 */ WaypointPath* m_next;  // in the queue (NULL if not queued)
    /* 0x04 */ WaypointPath* m_prev;
    /* 0x08 */ unsigned int m_from;              // from
    /* 0x0C */ unsigned int m_to;              // to
    /* 0x10 */ Array<unsigned long>* m_path;    // the path (NULL until searched)
};

// The head of the queue of paths, laid out like the start of a path
struct WaypointPathQueue {
    WaypointPathQueue() {
        m_next = (WaypointPath*)this;
        m_prev = (WaypointPath*)this;
    }

    /* 0x00 */ WaypointPath* m_next;
    /* 0x04 */ WaypointPath* m_prev;
};

// The waypoints, and the queue of paths to find along them
class WaypointGraph {
public:
    WaypointGraph(World* a_world);
    virtual ~WaypointGraph();
    virtual bool Init(void* a_data);
    // Finds up to 2 of the queued paths
    virtual bool Update(float a_dt);
    virtual bool fn_vt14();

    // The waypoint nearest a_position (in a_zone if given; a_sector -1 for any sector)
    int FindNearestWaypoint(const Vector3* a_position, Zone* a_zone, unsigned int a_sector,
                            bool a_usedOnly) const;
    // The id of the waypoint with the name (-1 if none)
    int FindWaypoint(const char* a_name);
    void FindPath(WaypointPath* a_path);
    // Queues a path, or finds it at once if a_now
    void QueuePath(WaypointPath* a_path, bool a_now);
    // Takes it off the queue
    void DequeuePath(WaypointPath* a_path);
    // Frees its waypoints
    void FreePath(WaypointPath* a_path);

    /* 0x04 */ World* m_world;
    /* 0x08 */ unsigned int m_sectorCount;
    /* 0x0C */ WaypointSector* m_sectors;
    /* 0x10 */ unsigned int m_pointCount;
    /* 0x14 */ Waypoint* m_points;  // the waypoints
    /* 0x18 */ unsigned int m_nameCount;
    /* 0x1C */ WaypointName* m_names;
    /* 0x20 */ NameTable m_nameTable;         // name -> waypoint id
    /* 0x2C */ unsigned short* m_links;         // links: the waypoint each leads to
    /* 0x30 */ float* m_linkCosts;
    /* 0x34 */ WaypointSearchState* m_searchStates;
    /* 0x38 */ Array<unsigned short> m_openList;
    /* 0x48 */ Array<unsigned short> m_reopenList;  // closed ones with a new, lower cost
    /* 0x58 */ WaypointPathQueue m_queue;
    /* 0x60 */ FreePool<Array<unsigned long> > m_pathPool;
};

#endif
