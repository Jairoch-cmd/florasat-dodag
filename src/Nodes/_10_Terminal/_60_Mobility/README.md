# Terminal Mobility

## Overview

The terminal mobility layer models movement patterns for mobile IoT devices, supporting stationary and mobile deployments.

## Architecture

```
_60_Mobility/
└── Ter_Mob: Mobility models for terminals
```

**Key Components:**

- **Ter_Mob**: Mobility controller
  - Stationary (fixed lat/lon)
  - Random waypoint

## Mobility Models

- **StaticMobility**: Fixed position (sensors, stations)
- **RandomWaypointMobility**: Random movement in area

## Configuration

```ini
*.terminal[*].mobility.typename = "StaticMobility"
*.terminal[*].mobility.latitude = 60.45deg
*.terminal[*].mobility.longitude = 22.27deg
```

## Implementation Details

- Uses INET mobility interfaces
