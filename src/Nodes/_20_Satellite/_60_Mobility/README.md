# Satellite Mobility

## Overview

The satellite mobility layer implements orbital mechanics using NORAD TLE data for realistic LEO satellite trajectories.

## Architecture

```
_60_Mobility/
├── Sat_Mob_NoradA: TLE-based orbital propagation
└── Sat_Mob_SatelliteMobility: Generic LEO mobility
```

**Key Components:**

- **Sat_Mob_NoradA**: Extends `INorad` for TLE-based positioning
  - Loads two-line element sets
  - Uses SGP4/SDP4 propagators
  - Updates position at configured intervals
  - Provides lat/lon/alt to other modules

- **Sat_Mob_SatelliteMobility**: Simplified circular orbit model

## Orbital Mechanics

- **TLE Input**: Two-line elements from online sources or configuration
- **Propagation**: SGP4 algorithm for position at any time
- **Coordinates**: ECI (Earth-Centered Inertial) → Geodetic (lat/lon/alt)
- **Update Rate**: Configurable (e.g., 1s intervals)

## Configuration

```ini
*.satellite[*].mobility.typename = "Sat_Mob_NoradA"
*.satellite[*].mobility.tleFile = "iridium.tle"
*.satellite[*].mobility.updateInterval = 1s
*.satellite[*].mobility.startTime = "2025-01-01 00:00:00"
```

## Implementation Details

- Fetches TLE from online databases or local files
- Caches TLE data per satellite
- Computes elevation/azimuth to ground points
- Integrates with topology control for visibility calculations
