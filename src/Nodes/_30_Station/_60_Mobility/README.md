# Ground Station Mobility

## Overview

The ground station mobility layer defines fixed geographic positions for ground infrastructure.

## Architecture

```
_60_Mobility/
└── Sta_Mob_StationMobility: Fixed position mobility
```

**Key Components:**

- **Sta_Mob_StationMobility**: Stationary positioning
  - Fixed latitude/longitude/altitude
  - Coordinate system conversions
  - Elevation/azimuth calculations to satellites

## Configuration

Ground station locations in `.ini`:
```ini
*.station[*].mobility.typename = "Sta_Mob_StationMobility"
*.station[*].mobility.latitude = 60.45   # Oulu, Finland
*.station[*].mobility.longitude = 22.27
*.station[*].mobility.altitude = 50
```

## Typical Locations

- **High Latitude**: Polar orbit coverage (Svalbard, Alaska, Oulu)
- **Equatorial**: LEO constellation optimal (Kourou, Singapore)
- **Mid Latitude**: Balanced coverage (California, Spain, Australia)

## Implementation Details

- Extends INET `StaticMobility`
- Provides position for visibility calculations
- Computes elevation/azimuth to satellites via `INorad` interface
- Used by PHY layer for antenna pointing
