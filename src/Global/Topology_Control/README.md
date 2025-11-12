# Topology Control

## Overview

The Topology Control manages dynamic link connectivity for satellite networks, tracking ISL (Inter-Satellite Link) and GSL (Ground-Satellite Link) visibility and updating routing tables.

## Architecture

```
TopologyControl/
├── TopologyControlBase: Abstract base for topology management
└── ConstellationTopologyControl: Walker constellation topology
    ├── Tracks link state changes
    ├── Computes connectivity matrix
    └── Notifies routing modules
```

**Key Components:**

- **TopologyControlBase**: Interface for topology management with virtual methods for tracking changes
- **ConstellationTopologyControl**: Implements periodic topology updates
  - Computes visibility windows for ISL/GSL links
  - Maintains cost matrix for routing algorithms
  - Triggers routing updates on topology changes
  - Integrates with Dijkstra shortest-path

## Topology Updates

The module operates on time slices:
1. `timeSliceTimer` triggers periodic topology checks
2. Visibility computed based on satellite positions and elevation angles
3. Cost matrix updated (e.g., hop count, delay)
4. Routing modules notified via `trackTopologyChange()`

## Configuration

```ini
*.topologyControl.timeSliceInterval = 10s  # Update period
*.topologyControl.minElevation = 10deg     # GSL visibility threshold
```

## Implementation Details

- Uses `isStillConnectedAt()` to predict future link state
- Maintains `costMatrix` for all satellite pairs
- Coordinates with `Base_Routing` modules for route updates
- Supports proactive routing (compute routes before packets arrive)
